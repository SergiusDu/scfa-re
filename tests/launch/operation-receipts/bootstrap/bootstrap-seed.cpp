// Publish and verify the trial bootstrap receipt with the game's wire format.
#include "receipt-format_generated.h"

#include <array>
#include <cerrno>
#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string_view>

#include <sys/wait.h>
#include <unistd.h>

namespace
{
  using BootstrapTrial::Outcome;
  namespace fs = std::filesystem;
  constexpr std::uint16_t schema_version = 1;

  struct Evidence
  {
    Outcome outcome;
    unsigned prefix;
    int child_exit;
  };

  Outcome observedOutcome(
    unsigned prefix,
    int child_exit
  )
  {
    if (child_exit < 0)
      return Outcome::Interrupted;
    if (child_exit > 0)
      return Outcome::Failed;
    return prefix == 3 ? Outcome::Confirmed : Outcome::Begun;
  }

  bool valid(
    Evidence evidence
  )
  {
    return evidence.prefix <= 3 &&
      (evidence.child_exit == 0 ? evidence.prefix == 0 || evidence.prefix == 3 : evidence.prefix < 3) &&
      evidence.outcome == observedOutcome(evidence.prefix, evidence.child_exit);
  }

  template <typename Number>
  bool parse(
    std::string_view text,
    Number& value
  )
  {
    const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
    return result.ec == std::errc{} && result.ptr == text.data() + text.size();
  }

  bool readReceipt(
    const fs::path& path,
    std::string_view attempt,
    Evidence& evidence
  )
  {
    std::array<std::uint8_t, 512> bytes{};
    std::ifstream stream(path, std::ios::binary);
    stream.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
    if (!stream.eof() || stream.bad())
      return false;
    flatbuffers::Verifier verifier(bytes.data(), static_cast<std::size_t>(stream.gcount()));
    if (!BootstrapTrial::VerifySizePrefixedBootstrapReceiptBuffer(verifier))
      return false;
    const auto& receipt = *BootstrapTrial::GetSizePrefixedBootstrapReceipt(bytes.data());
    evidence = {receipt.outcome(), receipt.confirmed_prefix(), receipt.child_exit()};
    return receipt.schema_version() == schema_version && receipt.attempt()->string_view() == attempt && valid(evidence);
  }

  bool publish(
    const fs::path& path,
    std::string_view attempt,
    Evidence evidence
  )
  {
    if (!valid(evidence))
      return false;
    flatbuffers::FlatBufferBuilder builder;
    auto receipt = BootstrapTrial::CreateBootstrapReceipt(
      builder,
      schema_version,
      builder.CreateString(attempt),
      evidence.outcome,
      static_cast<std::uint8_t>(evidence.prefix),
      evidence.child_exit
    );
    BootstrapTrial::FinishSizePrefixedBootstrapReceiptBuffer(builder, receipt);
    fs::path pending = path;
    pending += ".pending";
    std::ofstream stream(pending, std::ios::binary | std::ios::trunc);
    stream.write(
      reinterpret_cast<const char*>(builder.GetBufferPointer()), static_cast<std::streamsize>(builder.GetSize())
    );
    stream.close();
    Evidence round_trip{};
    if (
      !stream || !readReceipt(pending, attempt, round_trip) || round_trip.outcome != evidence.outcome ||
      round_trip.prefix != evidence.prefix || round_trip.child_exit != evidence.child_exit
    )
      return false;
    std::error_code error;
    fs::rename(pending, path, error);
    return !error;
  }

  int runStage(
    char** command
  )
  {
    const pid_t child = fork();
    if (child == 0) {
      execv(command[0], command);
      _exit(127);
    }
    if (child < 0)
      return 125;
    int status{};
    pid_t completed;
    do {
      completed = waitpid(child, &status, 0);
    } while (completed < 0 && errno == EINTR);
    if (completed != child)
      return 125;
    if (WIFSIGNALED(status))
      return -WTERMSIG(status);
    return WIFEXITED(status) ? WEXITSTATUS(status) : 125;
  }
} // namespace

int main(
  int argc,
  char** argv
)
{
  if (argc < 4)
    return EXIT_FAILURE;
  const std::string_view command = argv[1];
  const fs::path path = argv[2];
  const std::string_view attempt = argv[3];
  if (attempt.empty() || attempt.size() > 64)
    return EXIT_FAILURE;

  Evidence evidence{};
  if (command == "begin" && argc == 4)
    return !fs::exists(path) && publish(path, attempt, {Outcome::Begun, 0, 0}) ? EXIT_SUCCESS : EXIT_FAILURE;
  if (command == "stage" && argc >= 6) {
    unsigned prefix{};
    if (
      !readReceipt(path, attempt, evidence) || evidence.outcome != Outcome::Begun || !parse(argv[4], prefix) ||
      prefix >= 3
    )
      return 125;
    const int child_exit = runStage(argv + 5);
    if (child_exit == 0)
      return EXIT_SUCCESS;
    const Evidence failure{observedOutcome(prefix, child_exit), prefix, child_exit};
    return publish(path, attempt, failure) ? EXIT_FAILURE : 125;
  }
  if (argc != 6 || !readReceipt(path, attempt, evidence))
    return EXIT_FAILURE;

  unsigned prefix{};
  int child_exit{};
  if (!parse(argv[4], prefix) || !parse(argv[5], child_exit))
    return EXIT_FAILURE;
  if (command == "verify")
    return evidence.outcome != Outcome::Begun && prefix == evidence.prefix && child_exit == evidence.child_exit
      ? EXIT_SUCCESS
      : EXIT_FAILURE;
  if (command == "finish" && evidence.outcome == Outcome::Begun) {
    const Evidence terminal{observedOutcome(prefix, child_exit), prefix, child_exit};
    return terminal.outcome != Outcome::Begun && publish(path, attempt, terminal) ? EXIT_SUCCESS : EXIT_FAILURE;
  }
  return EXIT_FAILURE;
}
