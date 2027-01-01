// Plant output failures and mark which game-build trial commands start.
#include <csignal>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <vector>

#include <unistd.h>

namespace
{
  using namespace std::literals;

  int produce(
    std::string_view mode,
    const char* output
  )
  {
    if (mode == "missing"sv)
      return 0;
    std::ofstream file(output, std::ios::binary | std::ios::trunc);
    if (mode == "wrong"sv)
      file << 'x';
    if (mode == "good"sv)
      file << "good\n";
    file.close();
    return !file;
  }

  void mark(
    const std::filesystem::path& path
  )
  {
    std::ofstream(path, std::ios::app).put('1');
  }

  int execute(
    char** argv
  )
  {
    execv(argv[0], argv);
    return 1;
  }

  int compile(
    std::string_view mode,
    char** command,
    bool cached
  )
  {
    const char* output = nullptr;
    const char* source = nullptr;
    for (char** argument = command + 1; *argument; ++argument) {
      if (*argument == "-o"sv && argument[1])
        output = argument[1];
      if (*argument == "-c"sv && argument[1])
        source = argument[1];
    }
    if (!output || !source)
      return cached ? execute(command) : 2;
    if (cached) {
      mark("compiler.starts");
    } else {
      const auto name = std::filesystem::path(source).stem().string();
      mark("compile-" + name + ".start");
      if (name != "answer")
        return execute(command);
    }
    if (mode == "good"sv)
      return execute(command);
    if (mode == "wrong-valid"sv) {
      std::vector<char*> args{command[0]};
      char answer[] = "-DRECEIPT_ANSWER=8";
      args.push_back(answer);
      for (char** arg = command + 1; *arg; ++arg)
        args.push_back(*arg);
      args.push_back(nullptr);
      return execute(args.data());
    }
    return produce(mode, output);
  }
} // namespace

int main(
  int argc,
  char** argv
)
{
  if (argc < 2)
    return 2;
  const std::string_view operation = argv[1];
  if (operation == "compile" && argc >= 4)
    return compile(argv[2], argv + 3, false);
  if (operation == "cache-compile" && argc >= 3) {
    const char* mode = std::getenv("RECEIPT_TRIAL_OBJECT");
    return mode ? compile(mode, argv + 2, true) : 2;
  }
  if (operation == "link" && argc >= 3) {
    mark("link.start");
    return execute(argv + 2);
  }
  if (operation == "consume" && argc == 3) {
    mark(argv[2]);
    return 0;
  }
  if (operation == "produce" && argc == 4) {
    mark(std::filesystem::path(argv[3]).parent_path() / "produce.start");
    return produce(argv[2], argv[3]);
  }
  if (operation == "verify" && argc == 4) {
    std::ifstream file(argv[3], std::ios::binary);
    char observed[6]{};
    file.read(observed, sizeof(observed));
    if (!(file.eof() && file.gcount() == 5 && std::string_view(observed, 5) == "good\n"))
      return 1;
    mark(argv[2]);
    return 0;
  }
  if (operation == "interrupt-parent" && argc == 2)
    return kill(getppid(), SIGTERM) == 0 ? 0 : 1;
  if (operation == "truncate" && argc == 3) {
    const auto bytes = std::filesystem::file_size(argv[2]);
    if (bytes == 0)
      return 1;
    std::filesystem::resize_file(argv[2], bytes - 1);
    return 0;
  }
  if (operation == "shell-topology" && argc == 4) {
    const auto shell = std::strtol(argv[2], nullptr, 10);
    return ((getpid() != shell) == (argv[3] == "child"sv)) ? 0 : 1;
  }
  return 2;
}
