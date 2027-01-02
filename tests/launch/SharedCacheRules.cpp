// scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
// Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
//
// What the checkouts of a user share (cmake/cache/cache.cmake): it never gives a wrong file, never stops a build, and
// is never deleted under a build that uses it. The downloads and the parts that are built once are kept in it.
#include "FileOnlyGitClone.h"
#include "Rules.h"
#include "TextWords.h"

#include <ranges>

namespace
{
  using namespace rules;

  constexpr const char* kShared = "cmake/cache/cache.cmake";
  constexpr const char* kStore = "cmake/cache/store.cmake";
  constexpr const char* kDownloads = "cmake/cache/downloads.cmake";
  constexpr const char* kDependencies = "cmake/deps/dependencies.cmake";
  constexpr const char* kOnce = "cmake/cache/build-once-run.cmake";
  constexpr const char* kChecks = "cmake/cache/known-checks.cmake";
  constexpr const char* kLock = "cmake/base/files/lock.cmake";
  constexpr const char* kAtomicWrite = "cmake/base/files/atomic-byte-replacement.cmake";
  constexpr const char* kClient = "cmake/deps/of-posix.cmake";
  constexpr const char* kInterface = "cmake/assets/ui-archive.cmake";

  const std::vector<Need> kNeeds{
    // ---- An entry is what it says ----
    {kStore,
     "",
     "file",
     {"SHA256", "${FOLDER}/${name}"},
     "the digests must be those of the files that were made, not of their copies: then a copy that the disk cut short "
     "is found"},
    {kStore,
     "",
     "if",
     {"NOT", "have", "STREQUAL", "sums"},
     "on a full disk file(WRITE) writes half a list and says nothing"},
    {kShared,
     "_scfa_cache_has_files",
     "if",
     {"NOT", "have", "STREQUAL", "whole"},
     "the last line of SHA256SUMS is the digest of the lines before it. Without this a list that was cut short makes "
     "half an entry look whole"},
    {kShared,
     "_scfa_cache_has_files",
     "if",
     {"have", "STREQUAL", "sums"},
     "the digests of the files must be compared at every use: a power failure leaves files with other content"},
    {kShared,
     "scfa_cache_fetch",
     "scfa_delete_made",
     {"${dir}", "${path}"},
     "a damaged entry must go, or every build finds it damaged again and none replaces it"},
    {kShared,
     "scfa_cache_dir",
     "_scfa_cache_refuse",
     {"${dir}", "*no whole path*"},
     "a wrong SCFA_CACHE_DIR would stop the build, which goes on without a cache in every other case"},
    {kDependencies,
     "_scfa_delete_tree",
     "file",
     {"RENAME", "${dir}", "${_old}"},
     "a configure that is ended while it deletes would leave half a tree, without the record of its archive: that one "
     "is taken for somebody's own and kept"},
    {"cmake/cache/build-once.cmake",
     "scfa_build_once",
     "list",
     {"APPEND", "watched", "${state}"},
     "an edit in the sources of a submodule would not be built: its commit stays the same"},
    {"cmake/deps/ffmpeg/configured.cmake",
     "_scfa_build_ffmpeg",
     "externalproject_add_stepdependencies",
     {"scfa_ffmpeg_build", "configure", "${_scfa_ffmpeg_pin}"},
     "another release of FFmpeg would not be built on Linux and Android in a folder that was kept"},
    {"cmake/deps/dxc/build.cmake",
     "scfa_add_dxc",
     "add_custom_command",
     {"OUTPUT", "${CMAKE_CURRENT_BINARY_DIR}/${name}", "DEPENDS", "${_scfa_dxc_prefix}/result/${name}"},
     "a new DXC would not come beside the client on Android and macOS until something else links the client: the app "
     "keeps the old one"},
    {"cmake/deps/dxc/build.cmake",
     "scfa_link_after_dxc",
     "set_property",
     {"${program}", "LINK_DEPENDS", "${file}"},
     "whoever builds the client would get no DXC beside it, or an old one"},
    {"cmake/programs/client.cmake",
     "scfa_add_client",
     "scfa_link_after_dxc",
     {"scfa_client"},
     "whoever builds the client would get no DXC beside it, or an old one"},
    {"cmake/cache/build-once.cmake",
     "scfa_submodule_state",
     "add_custom_target",
     {"${target}_state_${name}", "-DOUT=${state}"},
     "nobody would look for such an edit"},
    {"cmake/cache/build-once.cmake",
     "scfa_build_once",
     "add_custom_command",
     {"COMMENT", "*waits while another build makes it*"},
     "Ninja shows what a step prints only when it has ended, so a build that waits for another one's DXC says nothing "
     "for half an hour"},
    {kDownloads,
     "scfa_has_sha256",
     "execute_process",
     {"-E", "sha256sum", "${file}"},
     "file(SHA256) ends the configure at a file that this user cannot read, as after a build of the user root"},
    {kDownloads,
     "_scfa_download_bytes",
     "file",
     {"DOWNLOAD", "TLS_VERIFY", "ON"},
     "CMake does not check the server's certificate by itself"},
    {kDownloads,
     "scfa_download_commit",
     "execute_process",
     {"maintenance.auto=false", "fetch", "--depth"},
     "Git goes on tidying up after a fetch, in a folder that somebody may delete in this moment"},
    {kDownloads,
     "scfa_download_commit",
     "execute_process",
     {"init", "--bare", "--template="},
     "a template of the user's would put hooks into the repository that every checkout clones from"},

    // ---- Nothing of it stops a build ----
    {kShared,
     "scfa_cache_lock",
     "execute_process",
     {"-E", "touch", "RESULT_VARIABLE"},
     "file(LOCK) ends the build at a lock that is closed to this user"},
    {kShared,
     "_scfa_cache_notes",
     "execute_process",
     {"-E", "cat"},
     "file(READ) ends the build when another one replaces the note in this moment"},
    {kLock,
     "_scfa_lock_words",
     "execute_process",
     {"-E", "cat"},
     "file(READ) ends the build when the other one deletes its words in this moment"},
    {kDownloads,
     "_scfa_get_file",
     "file",
     {"CREATE_LINK", "${shared}", "RESULT", "COPY_ON_ERROR"},
     "without RESULT a disk that has no links ends the build, and without COPY_ON_ERROR another disk gets nothing"},

    // ---- Who needs what ----
    {kShared,
     "_scfa_cache_notes",
     "list",
     {"FILTER", "names", "EXCLUDE"},
     "a note that is being written would count as one that names nothing"},
    {kShared,
     "_scfa_cache_notes",
     "set",
     {"${unread}", "${why}"},
     "when a note cannot be read, its entries must stay: `clean unused` would delete what a checkout needs"},
    {kShared,
     "scfa_cache_use",
     "scfa_write_file",
     {"failed", "${file}"},
     "`clean unused` deletes what no checkout noted"},

    // ---- Built once: what counts ----
    {kOnce, "make_key", "file", {"READ", "${RECIPE}"}, "another option of the commands must make the files anew"},
    {kOnce, "make_key", "run_recipe", {"failed", "ASK"}, "another version of a tool must make the files anew"},
    {kOnce, "make_key", "scfa_cache_system", {"system"}, "the tools and libraries of another system make other files"},
    {kOnce,
     "make_key",
     "foreach",
     {"INPUTS", "${STEP}"},
     "another source, and another version of this step, must make the files anew"},
    {kOnce, "make_key", "content_digest", {"${input}"}, "times say nothing: git gives a file the time of the checkout"},
    {kOnce,
     "",
     "if",
     {"after", "STREQUAL", "key"},
     "when a source is saved while the commands run, nobody knows of which text the files are"},
    {kOnce,
     "share_result",
     "string",
     {"FIND", "${content}", "${path}/"},
     "a file that names a folder of this checkout would name it to every other one"},
    {kOnce,
     "",
     "cmake_host_system_information",
     {"NUMBER_OF_LOGICAL_CORES"},
     "without the number of jobs that the build got, one for each hardware thread of this computer"},

    // ---- Kept checks of configure: what counts ----
    {kChecks,
     "_scfa_checks_entry",
     "foreach",
     {"CPATH",
      "C_INCLUDE_PATH",
      "OBJC_INCLUDE_PATH",
      "CPLUS_INCLUDE_PATH",
      "LIBRARY_PATH",
      "COMPILER_PATH",
      "CCC_OVERRIDE_OPTIONS"},
     "the compiler reads folders and options from these variables, which no digest covers"},
    {kChecks,
     "_scfa_checks_compiler",
     "if",
     {"NOT", "version", "MATCHES", "Configuration file:"},
     "a configuration file of clang can name folders that no digest covers"},
    {kChecks,
     "_scfa_checks_entry",
     "list",
     {"APPEND", "files", "*/SDKSettings.json", "*/SystemVersion.plist"},
     "the folder of the SDK keeps its name in an update, and its headers do not stay the same"},
    {kChecks,
     "_scfa_checks_entry",
     "file",
     {"GLOB", "${pattern}/CMakeLists.txt", "${pattern}/cmake/*"},
     "these files say what a check asks"},
    {kChecks, "_scfa_checks_entry", "execute_process", {"/usr/bin/ld", "-v"}, "another linker may answer otherwise"},
    {kChecks,
     "_scfa_checks_entry",
     "string",
     {"CONCAT", "settings", "*_FLAGS*", "*OSX_*", "*TRY_COMPILE_*"},
     "a check is compiled with these settings"},
    {kChecks,
     "_scfa_checks_entry",
     "file",
     {"GLOB_RECURSE", "headers"},
     "Apple's compiler also looks into /usr/local, where other programs put headers"},
    {kChecks,
     "scfa_keep_checks",
     "if",
     {"$CACHE{${answer}}", "STREQUAL", "1"},
     "only a yes may be kept. A no can also come from a full disk, and every later build would believe it"},
    {kChecks,
     "scfa_keep_checks",
     "if",
     {"commands", "MATCHES", "Run Build Command", "NOT"},
     "a check that read a file outside of the SDK must be asked again in every build folder"},

    // ---- The DirectX SDK, which CMake unpacks rightly and calls it an error ----
    {kDependencies,
     "scfa_dependency_dxsdk",
     "_scfa_unpack",
     {"${_scfa_dxsdk_contents}"},
     "a CMake that reports an error after the last file would stop every configure on Windows, #874"},
    {kDependencies,
     "_scfa_unpack",
     "scfa_folder_sha256",
     {"_out", "${scratch}"},
     "nothing would tell whether all files came out, and whether they are the right ones, #874"},
    {kDependencies,
     "_scfa_unpack",
     "if",
     {"NOT", "_out", "STREQUAL", "contents"},
     "the contents decide, not what the unpacker says of them: wrong or missing files have to stop the build, #874"},
    {kDependencies,
     "_scfa_unpack",
     "scfa_ask",
     {"EACH_END_BECAUSE", "tar", "xf", "${_own}", "ERROR_VARIABLE", "_complaint"},
     "file(ARCHIVE_EXTRACT) ends the configure at the first complaint, before anybody looks at the files, #874"},

    {"cmake/cache/tool-steps/every-tool.cmake",
     "_scfa_unpack_tool",
     "file",
     {"TOUCH_NOCREATE", "${files}"},
     "a tool's files would be as old as in their archive, and what an older release compiled would count as newer"},

    {"cmake/options/compile/compiler-cache.cmake",
     "",
     "include",
     {"*/base/files/glob.cmake"},
     "scfa_glob_pattern would be there only when another file included it before"},
    // ---- The name of a shared folder hangs on the code that fills it, whole, as it stands ----
    {"cmake/cache/bring-tools.cmake",
     "_scfa_tool_place",
     "scfa_digest_of_files",
     {"${steps}"},
     "a changed step would leave the old folder under the same name: tests/launch/names-of-tool-folders.cmake"},
    {"cmake/deps/cxx-library/make-once-for-windows.cmake",
     "_scfa_cxx_library",
     "scfa_digest_of_files",
     {"${CMAKE_CURRENT_FUNCTION_LIST_FILE}",
      "*/runtime-sources.cmake",
      "*/windows-libc-overlay.cmake",
      "*/look-at-finished-library.cmake",
      "*/options-of-the-cxx-library.cmake",
      "*/triple-of-system.cmake",
      "*/verify-the-cxx-library.cmake"},
     "after a changed step the library of before would go into the game"},

    // ---- The interface has its typeface, Exo 2 ----
    {kClient,
     "_scfa_fetch_for_posix",
     "list",
     {"SCFA_DEPENDENCIES_ONLY", "exo2"},
     "nothing else brings it to the clients of Linux, macOS and Android"},
    {kInterface,
     "scfa_add_ui_archive",
     "scfa_fault",
     {"file-stays", "FOUND", "${face}*"},
     "without it the build stops at a file that it cannot copy, and does not say how to get it"},
  };

  TEST(
    SharedCacheRules,
    NothingThatKeepsItRightIsLeftOut
  )
  {
    ExpectKept([](const Texts& texts) {
      return Missing(texts, kNeeds);
    });
  }

  TEST(
    SharedCacheRules,
    NothingThatKeepsItRightIsLeftOut_FindsEachWord
  )
  {
    ExpectEveryWordCounts(kNeeds);
  }

  const std::vector<Order> kOrders{
    {kDependencies,
     "scfa_dependency_submodule",
     "^execute_process COMMAND \\$\\{_from_cache\\}",
     "^scfa_end_download_commit",
     "`clean cache` in another checkout would delete the repository while Git copies it"},
    {kDependencies,
     "_scfa_update_dependencies",
     "^scfa_try_lock other",
     "^_scfa_missing_dependencies missing",
     "another configure may be replacing a dependency, and the notes that the look reads are gone for that moment"},
    {kDependencies,
     "_scfa_update_dependencies",
     "^if missing AND closed",
     "^_scfa_init_submodules",
     "without the lock two configures would fetch and replace the same dependency at once"},
    {kShared,
     "scfa_cache_fetch",
     "^execute_process .*copy_directory",
     "^_scfa_cache_has_files right",
     "the copy is what the build reads, so the copy must be compared, not the entry before it"},
    {kShared,
     "scfa_cache_fetch",
     "^_scfa_cache_has_files right",
     R"(^set \$\{found\} \$\{right\})",
     "an entry counts as found only after its digests were compared"},
    {kShared,
     "scfa_cache_use",
     "^scfa_write_file",
     R"(^scfa_delete_made .*\$\{others\})",
     "`clean unused` may look between the two, and must find a note of this checkout at every moment"},
    {kShared,
     "scfa_cache_delete",
     "^scfa_move",
     R"(^scfa_delete_made .*\$\{dir\}/\$\{entry\})",
     "a deletion that is stopped halfway would leave half an entry under the name of a whole one"},
    {kStore, "", "^file WRITE .*SHA256SUMS", "^if NOT have STREQUAL sums", "the list is compared after it is written"},
    {kStore,
     "",
     "^if NOT have STREQUAL sums",
     "^scfa_move",
     "an entry has its name only when it is complete: others take it as soon as the name is there"},
    {kAtomicWrite,
     "",
     "^file SHA256",
     "^if NOT have STREQUAL wanted$",
     "the saved bytes must be measured before comparison"},
    {kAtomicWrite,
     "",
     "^if NOT have STREQUAL wanted$",
     "^file RENAME",
     "a full disk would leave half a file under the name"},
    {kDownloads,
     "_scfa_get_file",
     R"(^scfa_has_sha256 right \$\{own\})",
     R"(^_scfa_share_file \$\{own\} \$\{entry\}$)",
     "a file that somebody changed in this checkout would be given to every other one"},
    {kDownloads,
     "_scfa_get_file",
     R"(^scfa_has_sha256 right \$\{shared\})",
     R"(^file CREATE_LINK \$\{shared\})",
     "the archive is one file for all checkouts, and any of them may have changed it"},
    {kDownloads,
     "_scfa_get_file",
     "^if have STREQUAL sha256",
     R"(^scfa_move failed \$\{made\} \$\{own\})",
     "a download that was cut short, or that somebody replaced on the server, would be unpacked"},
    {kDownloads,
     "scfa_download_commit",
     "^execute_process .*fetch .*refs/heads/pin",
     "^scfa_cache_finish",
     "others clone from the repository as soon as it has its name"},
    {kDependencies,
     "_scfa_download_tree",
     R"(^file WRITE .*/\.scfa-download )",
     R"(^file RENAME \$\{_tree\} )",
     "a configure that is ended between the two would leave a library without the record of its version, and no later "
     "version replaces such a one"},
    {kDependencies,
     "_scfa_unpack",
     R"(^file COPY_FILE .*\$\{_own\})",
     R"(^scfa_has_sha256 _right \$\{_own\})",
     "what is compared must be a copy that nobody else can change before it is unpacked"},
    {kDependencies,
     "_scfa_unpack",
     R"(^scfa_has_sha256 _right \$\{_own\})",
     R"(^file ARCHIVE_EXTRACT INPUT \$\{_own\})",
     "an archive with another digest would be unpacked and compiled"},
    {kOnce,
     "",
     "^file REMOVE_RECURSE .*key.txt",
     "^run_recipe failed COMMAND",
     "after a build that was stopped halfway, the old key would stand for half of the new files"},
    {kOnce,
     "",
     "^run_recipe failed COMMAND",
     "^make_key after",
     "whether a source changed meanwhile can be told only after the commands ran"},
    {kOnce, "", "^make_key after", "^share_result", "files of sources that changed meanwhile are not for others"},
    {kOnce,
     "share_result",
     "^string FIND",
     "^scfa_cache_store",
     "the paths in a file are looked for before it is shared"},
  };

  TEST(
    SharedCacheRules,
    ItsStepsAreInTheOrderThatKeepsItRight
  )
  {
    ExpectKept([](const Texts& texts) {
      return OutOfOrder(texts, kOrders);
    });
  }

  TEST(
    SharedCacheRules,
    ItsStepsAreInTheOrderThatKeepsItRight_FindsEachSwap
  )
  {
    ExpectEveryOrderCounts(kOrders);
  }

  struct CacheCheck
  {
    const char* file;
    const char* plant;
    const char* expected;
    const char* why;
    const char* todo;
    bool (*breaks)(const Command&);
  };

  bool WordIs(
    const Command& command,
    const std::string_view word
  )
  {
    return std::ranges::find(command.words, word, &Word::text) != command.words.end();
  }

  bool CanFetchFrom(
    const Command& command,
    const std::initializer_list<std::pair<std::string_view, std::string_view>> places
  )
  {
    return std::ranges::any_of(places, [&](const auto& place) {
      return command.file == place.first && command.function == place.second;
    });
  }

  bool NoisyCacheFailure(
    const Command& command
  )
  {
    return (command.file == kShared || command.file == "cmake/base/files/lock.cmake") && command.name == "message" &&
      (command.At(0) == "FATAL_ERROR" || command.At(0) == "SEND_ERROR") &&
      !CanFetchFrom(
             command,
             {{kShared, "scfa_cache_dir"},
              {kShared, "scfa_cache_path"},
              {"cmake/base/files/lock.cmake", "scfa_wait_for_lock"}}
      );
  }

  bool UsesLibraryDirectory(
    const Command& command
  )
  {
    static constexpr std::array names{"SCFA_FREETYPE_DIR", "SCFA_MSDFGEN_DIR", "SCFA_ZSTD_DIR", "SCFA_GTEST_DIR"};
    return std::ranges::any_of(command.words, [&](const Word& word) {
      return std::ranges::any_of(names, [&](const std::string_view name) {
        return word.text.contains(name);
      });
    });
  }

  bool IsBuildScript(
    const std::string_view file
  )
  {
    return file == "CMakeLists.txt" ||
      ((file.starts_with("cmake/") || file.starts_with("tests/")) &&
       (file.ends_with(".cmake") || file.ends_with("CMakeLists.txt")));
  }

  bool ChecksBeforeCompiling(
    const Command& command
  )
  {
    return IsBuildScript(command.file) && !command.file.starts_with("cmake/launch/") &&
      !CanFetchFrom(command, {{"cmake/cache/tool-steps/every-tool.cmake", "_scfa_unpack_tool"}});
  }

  bool ProgramCall(
    const Command& command
  )
  {
    return command.name == "execute_process" || command.name == "add_custom_command";
  }

  const CacheCheck kCacheChecks[]{
    {kShared,
     R"(file(READ "cache/CACHEDIR.TAG" tag))",
     "READ",
     "file() can stop the build if the cache is closed or files disappear",
     "Use cmake -E or scfa_write_file and check the result",
     [](const Command& call) {
    static constexpr std::array actions{
      "READ", "STRINGS", "SHA256", "WRITE", "APPEND", "TOUCH", "COPY", "MAKE_DIRECTORY", "SIZE", "INSTALL"
    };
    return call.file == kShared && call.name == "file" && std::ranges::find(actions, call.At(0)) != actions.end();
  }},
    {kShared,
     R"(file(RENAME "made" "path"))",
     "RENAME",
     "a failed rename without RESULT stops the build",
     "Give it RESULT and go on without the cache",
     [](const Command& call) {
    return call.file == kShared && call.name == "file" && call.At(0) == "RENAME" && !WordIs(call, "RESULT");
  }},
    {kShared,
     R"(message(FATAL_ERROR "The cache is full"))",
     "FATAL_ERROR",
     "a full, closed, damaged or missing cache may only cost time",
     "Say it with message(NOTICE ...) and continue",
     NoisyCacheFailure},
    {kShared,
     "execute_process(COMMAND x COMMAND_ERROR_IS_FATAL ANY)",
     "COMMAND_ERROR_IS_FATAL",
     "a full, closed, damaged or missing cache may only cost time",
     "Take the RESULT_VARIABLE and continue",
     [](const Command& call) {
    return (call.file == kShared || call.file == "cmake/base/files/lock.cmake" ||
            call.file == "cmake/cache/rights.cmake") &&
      call.name == "execute_process" && WordIs(call, "COMMAND_ERROR_IS_FATAL");
  }},
    {kShared,
     "scfa_delete_made(kept \"${dir}\" \"${dir}/locks\")",
     "scfa_delete_made",
     "other builds are working in these folders",
     "Delete single entries, each under its lock",
     [](const Command& call) {
    if (call.file != kShared) {
      return false;
    }
    const auto action = call.At(0);
    const bool deletes =
      (call.name == "file" && (action == "REMOVE" || action == "REMOVE_RECURSE" || action == "RENAME")) ||
      (call.name == "execute_process" && WordIs(call, "-E") && WordIs(call, "rm")) ||
      (call.name == "scfa_delete_made" && action == "kept" && call.At(1) == "${dir}");
    if (!deletes) {
      return false;
    }
    const auto firstPath = call.name == "scfa_delete_made" ? 2U : 1U;
    return std::ranges::any_of(call.words | std::views::drop(firstPath), [](const Word& word) {
      static constexpr std::array paths{
        "${dir}",
        "${dir}/downloads",
        "${dir}/built",
        "${dir}/objects",
        "${dir}/locks",
        "${dir}/used-by",
        "${dir}/CACHEDIR.TAG"
      };
      return std::ranges::find(paths, word.text) != paths.end();
    });
  }},
    {kDependencies,
     "file(REMOVE_RECURSE \"${_dir}\")",
     "REMOVE_RECURSE",
     "stopping during deletion leaves a half tree that looks like somebody's checkout",
     "Call _scfa_delete_tree",
     [](const Command& call) {
    return call.file == kDependencies && call.name == "file" && call.At(0) == "REMOVE_RECURSE" &&
      std::ranges::any_of(call.words, [](const Word& word) {
      return word.text.contains("${dir}") || word.text.contains("${_dir}") ||
        word.text.contains("${SCFA_DEPENDENCIES_DIR}");
    });
  }},
    {kDependencies,
     "if(NOT SCFA_ZSTD_DIR)\nendif()",
     "SCFA_ZSTD_DIR",
     "a usual folder kept in the cache looks like somebody's checkout on the next configure",
     "Ask scfa_library_folder (cmake/deps/library-folder.cmake)",
     [](const Command& call) {
    return call.file == kDependencies && call.name == "if" && UsesLibraryDirectory(call);
  }},
    {kDependencies,
     "set(SCFA_ZSTD_DIR x CACHE PATH y)",
     "SCFA_ZSTD_DIR",
     "a usual folder kept in the cache looks like somebody's checkout on the next configure",
     "Ask scfa_library_folder (cmake/deps/library-folder.cmake)",
     [](const Command& call) {
    return (call.file.starts_with("cmake/deps/") || call.file == "cmake/dependencies.cmake") && call.name == "set" &&
      UsesLibraryDirectory(call);
  }},
    {kDependencies,
     "file(DOWNLOAD https://a.b/c d)",
     "DOWNLOAD",
     "each checkout fetches it again and has no digest to compare",
     "Call scfa_download with the digest in its row",
     [](const Command& call) {
    return IsBuildScript(call.file) && call.name == "file" && call.At(0) == "DOWNLOAD" &&
      !CanFetchFrom(
             call,
             {{"cmake/cache/downloads.cmake", "_scfa_download_bytes"},
              {"cmake/launch/commands/update.cmake", "scfa_ask_for_mod"},
              {"cmake/launch/commands/update.cmake", "scfa_replace_mod"},
              {"cmake/launch/commands/update.cmake", "scfa_mod_is_edited"},
              {"cmake/base/tools/updates.cmake", "_scfa_read_page"},
              {"cmake/base/tools/updates.cmake", "scfa_image_digest"},
              {"cmake/base/tools/updates.cmake", "_scfa_named_digests"},
              {"cmake/base/tools/updates.cmake", "scfa_raise_lines"},
              {"cmake/launch/with.cmake", "_scfa_with_ask"}}
      );
  }},
    {kDependencies,
     "_scfa_download_bytes(status log https://a.b/c d)",
     "_scfa_download_bytes",
     "the transport does not verify a digest or decide which current source a check needs",
     "Use the checked download or the live source reader",
     [](const Command& call) {
    return IsBuildScript(call.file) && call.name == "_scfa_download_bytes" &&
      !CanFetchFrom(
             call,
             {{"cmake/cache/downloads.cmake", "_scfa_get_file"}, {"cmake/cache/downloads.cmake", "scfa_newest_file"}}
      );
  }},
    {kDependencies,
     "file(ARCHIVE_EXTRACT INPUT a.zip DESTINATION b)",
     "ARCHIVE_EXTRACT",
     "old archive times leave the previous version's objects in the build",
     "Add TOUCH before PATTERNS",
     [](const Command& call) {
    return ChecksBeforeCompiling(call) && call.name == "file" && call.At(0) == "ARCHIVE_EXTRACT" &&
      !WordIs(call, "TOUCH");
  }},
    {kDependencies,
     "execute_process(COMMAND x -E tar xf a.zip)",
     "-E tar",
     "old archive times leave the previous version's objects in the build",
     "Add --touch behind the archive name",
     [](const Command& call) {
    if (!ChecksBeforeCompiling(call) || !ProgramCall(call)) {
      return false;
    }
    for (std::size_t at = 0; at + 2 < call.words.size(); ++at) {
      const auto flags = call.At(at + 2);
      if (
        call.At(at) == "-E" && call.At(at + 1) == "tar" && (flags.starts_with('x') || flags.starts_with("-x")) &&
        std::ranges::find(call.words | std::views::drop(at + 3), "--touch", &Word::text) == call.words.end()
      ) {
        return true;
      }
    }
    return false;
  }},
    {kDependencies,
     "externalproject_add(x URL https://a.b/c)",
     "URL",
     "these modules fetch past the digests and the shared cache",
     "Call scfa_download or scfa_download_commit (cmake/cache/downloads.cmake)",
     [](const Command& call) {
    return IsBuildScript(call.file) && (call.name == "fetchcontent_declare" || call.name == "externalproject_add") &&
      (WordIs(call, "URL") || WordIs(call, "GIT_REPOSITORY"));
  }},
    {kDependencies,
     "execute_process(COMMAND git clone https://a.b/c)",
     "clone",
     "each checkout fetches it again and has no digest to compare",
     "Call scfa_download or scfa_download_commit (cmake/cache/downloads.cmake)",
     [](const Command& call) {
    if (
      !IsBuildScript(call.file) || !ProgramCall(call) ||
      CanFetchFrom(
        call,
        {{"cmake/cache/downloads.cmake", "scfa_download_commit"},
         {"cmake/base/tools/tool-of.cmake", "_scfa_tools_for_workflow"},
         {"cmake/base/tools/advisories.cmake", "_scfa_ask_osv"},
         {"cmake/options/check-manuals.cmake", "scfa_wrong_manuals"}}
      )
    ) {
      return false;
    }
    for (std::size_t at = 0; at < call.words.size(); ++at) {
      const auto& word = call.words[at].text;
      if (
        word == "curl" || word == "wget" || (word == "clone" && (at == 0 || !IsFileOnlyGitClone(call, at - 1))) ||
        word == "pull" || word == "ls-remote" ||
        (word == "fetch" && (at == 0 || !call.words[at - 1].text.ends_with('-')))
      ) {
        return true;
      }
    }
    return false;
  }},
  };

  Breaches CacheProtectionFaults(
    const Texts& texts
  )
  {
    Breaches breaches;
    for (const auto& [file, text] : texts) {
      if (!IsBuildScript(file)) {
        continue;
      }
      for (const auto& call : CMakeCommands(file, text)) {
        for (const auto& check : kCacheChecks) {
          if (check.breaks(call)) {
            breaches.push_back({file, call.line, call.name + "(" + Line(call) + ")", check.why, check.todo});
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    SharedCacheRules,
    NeverStopsABuildAndNothingIsFetchedPastIt
  )
  {
    ExpectKept(CacheProtectionFaults);
  }

  TEST(
    SharedCacheRules,
    NeverStopsABuildAndNothingIsFetchedPastIt_FindsEachWay
  )
  {
    for (const auto& check : kCacheChecks) {
      SCOPED_TRACE(check.plant);
      ExpectFound(CacheProtectionFaults, {{check.file, check.plant}}, check.file, check.expected);
    }
    ExpectFound(
      CacheProtectionFaults,
      {{"cmake/deps/tracy.cmake",
        "FetchContent_Declare(tracy\n"
        "  URL ${_scfa_tracy_URLS} URL_HASH SHA256=${_scfa_tracy_SHA256})"}},
      "cmake/deps/tracy.cmake",
      "fetchcontent_declare"
    );
  }

  TEST(
    SharedCacheRules,
    NeverStopsABuildAndNothingIsFetchedPastIt_FindsClonesWithNetworkAccess
  )
  {
    const std::string file = kDependencies;
    const std::string prefix = "scfa_run(WHY \"copy the game's local revision\"\n"
                               " COMMAND \"${CMAKE_COMMAND}\" -E env ";
    const std::string clone = " git clone --quiet --local --shared --no-checkout -- \"${root}\" \"${folder}\"";
    const std::string local = prefix + "GIT_ALLOW_PROTOCOL=file" + clone;
    EXPECT_TRUE(CacheProtectionFaults({{file, local + ")"}}).empty());
    ExpectFound(CacheProtectionFaults, {{file, prefix + clone + ")"}}, file, "clone");
    ExpectFound(CacheProtectionFaults, {{file, prefix + "GIT_ALLOW_PROTOCOL=file:https" + clone + ")"}}, file, "clone");
    ExpectFound(CacheProtectionFaults, {{file, local + "\n COMMAND git clone https://a.b/c)"}}, file, "clone");
    const auto checksOut = prefix + "GIT_ALLOW_PROTOCOL=file git clone --local --shared -- \"${root}\" \"${folder}\")";
    ExpectFound(CacheProtectionFaults, {{file, checksOut}}, file, "clone");
  }

  /**
   * Whether the command line `line` has cmake -E or a tool of the shell change, copy or remove files.
   */
  bool ChangesFiles(
    std::string_view line
  )
  {
    bool byCMake = false; // the word before was -E
    while (line.contains(' ')) {
      const std::string_view word = TakeWord(line);
      if (word == "rm" || word == "mv" || word == "cp" || word == "ln") {
        return true;
      }
      if (
        byCMake &&
        (word == "rename" || word == "make_directory" || word.starts_with("copy") || word.starts_with("touch") ||
         word.starts_with("remove"))
      ) {
        return true;
      }
      byCMake = word == "-E";
    }
    return false;
  }

  /**
   * Only the functions of cmake/cache/cache.cmake change what is in the shared folder.
   */
  Breaches WritesFromOutside(
    const Texts& texts
  )
  {
    static const std::regex gives("scfa_cache_(path|dir|open|files|lock_file)");
    static const std::set<std::string> writes{
      "REMOVE",
      "REMOVE_RECURSE",
      "RENAME",
      "WRITE",
      "APPEND",
      "TOUCH",
      "TOUCH_NOCREATE",
      "COPY",
      "COPY_FILE",
      "MAKE_DIRECTORY",
      "CONFIGURE"
    };
    static const std::set<std::string> deletes{"scfa_delete_made", "scfa_replace", "scfa_move", "scfa_make_room"};
    Breaches breaches;
    std::map<std::string, std::set<std::string>> paths; // by function: the variables with a path in the shared folder
    for (const Command& command :
         CommandsOf(texts, R"((?!cmake/cache/(cache|store)\.cmake).*(\.cmake|CMakeLists\.txt))")) {
      std::set<std::string>& ours = paths[command.file + " " + command.function];
      if (std::regex_match(command.name, gives)) {
        ours.insert(command.At(0));
        continue;
      }
      const bool file = (command.name == "file" && writes.contains(command.At(0))) || deletes.contains(command.name);
      const std::string line = Line(command);
      if (!file && !((command.name == "execute_process" || command.name == "scfa_run_shown") && ChangesFiles(line))) {
        continue;
      }
      for (const std::string& variable : ours) {
        if (line.contains("${" + variable + "}")) {
          breaches.push_back(
            {command.file,
             command.line,
             command.name + "(" + line.substr(0, 60) + " ...) changes the shared cache",
             "other checkouts use it at this moment. Only the functions of cmake/cache/cache.cmake take "
             "the lock, keep half an entry from having a name, and go on when the disk is full",
             "Use scfa_cache_store, or scfa_cache_begin and scfa_cache_finish"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    SharedCacheRules,
    OnlyItsOwnFunctionsChangeIt
  )
  {
    ExpectKept(WritesFromOutside);
  }

  TEST(
    SharedCacheRules,
    OnlyItsOwnFunctionsChangeIt_FindsAnother
  )
  {
    for (const char* const write :
         {"file(REMOVE_RECURSE \"${there}/x\")",
          "scfa_delete_made(kept \"${there}\" \"${there}/x\")",
          "execute_process(COMMAND \"${CMAKE_COMMAND}\" -E rm -rf \"${there}\")"}) {
      const std::string planted =
        std::string("\nfunction(f)\n  scfa_cache_dir(there)\n  ") + write + "\nendfunction()\n";
      ExpectFound(
        WritesFromOutside, Planted(Checkout(), kDownloads, "", planted), kDownloads, "changes the shared cache"
      );
    }
  }

  /**
   * Whether a command takes the lock of an entry: scfa_cache_try_lock does so without waiting for whoever has it.
   */
  bool TakesTheLock(
    const Command& command
  )
  {
    return command.name == "scfa_cache_lock" || command.name == "scfa_cache_try_lock";
  }

  /**
   * Whoever makes, copies or deletes an entry has its lock, has only that one, and gives it back.
   */
  Breaches WorkWithoutTheLock(
    const Texts& texts
  )
  {
    static const std::regex work("scfa_cache_(fetch|store|begin|finish|delete|without)");
    std::map<std::string, std::vector<Command>> functions;
    for (const Command& command :
         CommandsOf(texts, R"((?!cmake/cache/(cache|store)\.cmake).*(\.cmake|CMakeLists\.txt))")) {
      functions[command.file + " " + command.function].push_back(command);
    }
    std::map<std::string, std::vector<bool>> calls;    // of a function, with the lock or without it
    std::vector<std::pair<Command, std::string>> open; // without a lock of the function itself
    Breaches breaches;
    const auto breach =
      [&](const Command& command, const std::string& what, const std::string& why, const std::string& todo) {
      breaches.push_back(
        {command.file, command.line, command.name + "(" + Line(command).substr(0, 50) + ") " + what, why, todo}
      );
    };
    for (const auto& [name, commands] : functions) {
      const Command* lock = nullptr;
      for (const Command& command : commands) {
        if (TakesTheLock(command)) {
          if (lock != nullptr) {
            breach(
              command,
              "takes a second lock",
              "two builds that each wait for the lock of the other never end",
              "Give the first one back before, with scfa_cache_unlock"
            );
          }
          lock = &command;
        } else if (command.name == "scfa_cache_unlock") {
          lock = nullptr;
        } else if (std::regex_match(command.name, work) && lock == nullptr) {
          open.emplace_back(command, command.function);
        }
        calls[command.name].push_back(lock != nullptr);
      }
      if (lock != nullptr) {
        breach(
          *lock,
          "is never given back",
          "every other checkout waits until this whole configure or build has ended",
          "Call scfa_cache_unlock with the same entry"
        );
      }
    }
    // A function that takes no lock may work under that of everybody who calls it.
    std::function<bool(const std::string&, int)> held = [&](const std::string& function, const int depth) {
      const auto called = calls.find(function);
      if (function.empty() || called == calls.end() || depth > 4) {
        return false;
      }
      if (std::ranges::all_of(called->second, std::identity{})) {
        return true;
      }
      for (const auto& [name, commands] : functions) {
        const std::string caller = name.substr(name.find(' ') + 1);
        if (
          std::ranges::any_of(
            commands,
            [&](const Command& command) {
          return command.name == function;
        }
          ) &&
          !held(caller, depth + 1)
        ) {
          return false;
        }
      }
      return true;
    };
    for (const auto& [command, function] : open) {
      // `clean` has the locks of all that is on its list (CleanRules.cpp).
      if (function != "scfa_delete_entries" && !held(function, 0)) {
        breach(
          command,
          "without the lock of the entry",
          "another build makes, copies or deletes it at the same time",
          "Call scfa_cache_lock before and scfa_cache_unlock after it"
        );
      }
    }
    return breaches;
  }

  /**
   * The lines that leave a function between scfa_cache_lock and scfa_cache_unlock.
   */
  Breaches ReturnsWithALock(
    const Texts& texts
  )
  {
    Breaches breaches;
    std::string locked;
    for (const Command& command : CommandsOf(texts, R"(cmake/.*\.cmake)")) {
      const std::string here = command.file + ' ' + command.function;
      if (TakesTheLock(command)) {
        locked = here;
      } else if (command.name == "scfa_cache_unlock") {
        locked.clear();
      } else if (command.name == "return" && !command.function.empty() && locked == here) {
        breaches.push_back(
          {command.file,
           command.line,
           "return() with the lock of an entry",
           "every other checkout waits for that entry until this process ends",
           "Call scfa_cache_unlock before it"}
        );
      }
    }
    return breaches;
  }

  TEST(
    SharedCacheRules,
    NoFunctionLeavesALockBehind
  )
  {
    ExpectKept(ReturnsWithALock);
  }

  TEST(
    SharedCacheRules,
    NoFunctionLeavesALockBehind_FindsAReturn
  )
  {
    const std::string begin =
      "    scfa_cache_begin(made \"${entry}\")\n    if(made) # else refused since the first line";
    ExpectFound(
      ReturnsWithALock, Planted(Checkout(), kDownloads, begin, "    return()\n" + begin), kDownloads, "return()"
    );
  }

  TEST(
    SharedCacheRules,
    EveryEntryIsUsedUnderItsLock
  )
  {
    ExpectKept(WorkWithoutTheLock);
  }

  TEST(
    SharedCacheRules,
    EveryEntryIsUsedUnderItsLock_FindsEachMistake
  )
  {
    const auto plant = [](const std::string& body, const std::string& part) {
      const std::string planted = "\nfunction(f)\n" + body + "\nendfunction()\n";
      ExpectFound(WorkWithoutTheLock, Planted(Checkout(), kOnce, "", planted), kOnce, part);
    };
    plant("scfa_cache_store(a b c)", "without the lock");
    plant("scfa_cache_lock(a)\nscfa_cache_lock(b)\nscfa_cache_unlock(b)", "a second lock");
    plant("scfa_cache_lock(a)\nscfa_cache_store(a b c)", "never given back");
    plant("scfa_cache_try_lock(who a)\nscfa_cache_delete(a)", "never given back");
    // The caller loses it: _scfa_get_file and _scfa_share_file have none of their own.
    ExpectFound(
      WorkWithoutTheLock,
      Planted(Checkout(), kDownloads, "scfa_cache_lock(\"${entry}\")\n  _scfa_get_file", "_scfa_get_file"),
      kDownloads,
      "without the lock"
    );
  }

  /**
   * The name of an entry has a digest of all that decides its content.
   */
  Breaches EntriesWithoutADigest(
    const Texts& texts
  )
  {
    static const std::regex entry(R"(^(downloads|built)/)");
    static const std::regex digest(R"(\$\{_?(digest|sha256|commit|want)\})");
    Breaches breaches;
    for (const Command& command :
         CommandsOf(texts, R"((?!cmake/cache/(cache|store)\.cmake|cmake/launch).*(\.cmake|CMakeLists\.txt))")) {
      for (const Word& word : command.words) {
        if (std::regex_search(word.text, entry) && !std::regex_search(word.text, digest)) {
          breaches.push_back(
            {command.file,
             command.line,
             "the entry " + word.text + " has no digest in its name",
             "checkouts of different versions would take each other's files",
             "Put a SHA-256 of all that decides the content into the name, or the commit"}
          );
        }
      }
    }
    return breaches;
  }

  TEST(
    SharedCacheRules,
    EveryEntryHasADigestInItsName
  )
  {
    ExpectKept(EntriesWithoutADigest);
  }

  TEST(
    SharedCacheRules,
    EveryEntryHasADigestInItsName_FindsAVersionNumber
  )
  {
    const Texts planted = Planted(Checkout(), kOnce, "", "\nscfa_cache_lock(\"built/dxc-${version}\")\n");
    ExpectFound(EntriesWithoutADigest, planted, kOnce, "built/dxc-${version}");
  }

  /**
   * Who takes an entry notes it, or `clean unused` deletes it under the checkout that needs it.
   */
  Breaches EntriesThatNobodyNotes(
    const Texts& texts
  )
  {
    static const std::map<std::string, std::string> notes{
      {"scfa_cache_fetch", "scfa_cache_use"},
      {"scfa_download", "scfa_use_download"},
      {"scfa_download_commit", "scfa_cache_use"}
    };
    std::map<std::string, std::set<std::string>> called;
    const Commands commands =
      CommandsOf(texts, R"((?!cmake/(cache/cache\.cmake|cache/downloads\.cmake)).*(\.cmake|CMakeLists\.txt))");
    for (const Command& command : commands) {
      called[command.file].insert(command.name);
    }
    Breaches breaches;
    for (const Command& command : commands) {
      const auto note = notes.find(command.name);
      if (note != notes.end() && !called[command.file].contains(note->second)) {
        breaches.push_back(
          {command.file,
           command.line,
           command.name + "(...) without " + note->second,
           "`scfa clean unused` deletes what no checkout noted, so the next build has to "
           "fetch or make it again",
           "Call " + note->second + " at every configure or build"}
        );
      }
    }
    return breaches;
  }

  TEST(
    SharedCacheRules,
    WhatACheckoutTakesItNotes
  )
  {
    ExpectKept(EntriesThatNobodyNotes);
  }

  TEST(
    SharedCacheRules,
    WhatACheckoutTakesItNotes_FindsAForgottenNote
  )
  {
    ExpectFound(
      EntriesThatNobodyNotes,
      Planted(Checkout(), kInterface, "", "\nscfa_download(a b c)\n"),
      kInterface,
      "scfa_download"
    );
  }

  /**
   * Each address of a download has a SHA-256 beside it, and each library in its row.
   */
  Breaches DownloadsWithoutADigest(
    const Texts& texts
  )
  {
    static const std::regex address("^https?://");
    static const std::regex digest("^[0-9a-f]{64}$");
    const Commands commands = CommandsOf(texts, R"((cmake|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)");
    Breaches breaches;
    const auto breach = [&](const Command& command, const std::string& url) {
      breaches.push_back(
        {command.file,
         command.line,
         url + " has no SHA-256",
         "a file that somebody changed on the server would be compiled into the engine",
         "Write the SHA-256 of the file beside its address, 64 digits"}
      );
    };
    for (const Command& row : commands) {
      if (row.name != "scfa_library") {
        continue;
      }
      if (std::ranges::contains(row.words, std::string_view("UNCHECKED"), &Word::text)) {
        // with the reason, which VersionRules asks for
        continue;
      }
      std::map<std::string, std::string> urls; // by the word before it, `any` for a library with one download
      std::set<std::string> digests;
      for (std::size_t i = 1; i + 1 < row.words.size(); ++i) {
        const std::string& word = row.words[i].text;
        const std::string& next = row.words[i + 1].text;
        if (word == "URL") {
          const bool one = std::regex_search(next, address);
          urls[one ? "any" : next] = one ? next : row.At(i + 2);
        } else if (word == "SHA256" && std::regex_match(row.At(i + 2), digest)) {
          digests.insert(next);
        }
      }
      for (const auto& [part, url] : urls) {
        if (!digests.contains(part)) {
          breach(row, url);
        }
      }
    }
    std::set<std::string> sums; // set(<name>_sha256 <digest>)
    for (const Command& command : commands) {
      if (command.name == "set" && Has(command, digest)) {
        sums.insert(command.file + " " + command.At(0));
      }
    }
    for (const Command& command : commands) {
      // Any other variable with an address may name a page.
      const bool list =
        (command.name == "set" || command.name == "list") && std::ranges::any_of(command.words, [](const Word& word) {
        return word.text.starts_with("_scfa_");
      });
      if (!list && command.name != "scfa_download") {
        continue;
      }
      const auto url = std::ranges::find_if(command.words, [](const Word& word) {
        return std::regex_search(word.text, address);
      });
      const std::string sum = std::regex_replace(
        std::regex_replace(command.At(0), std::regex("_url$"), "_sha256"), std::regex("_mirrors_"), "_"
      );
      if (url != command.words.end() && !Has(command, digest) && !sums.contains(command.file + " " + sum)) {
        breach(command, url->text);
      }
    }
    return breaches;
  }

  TEST(
    SharedCacheRules,
    EveryDownloadHasItsDigest
  )
  {
    ExpectKept(DownloadsWithoutADigest);
  }

  TEST(
    SharedCacheRules,
    EveryDownloadHasItsDigest_FindsOneThatIsMissingOrShort
  )
  {
    for (const std::string word : {"  FOLDER SDL3-<release>\n  SHA256 any ", "\n  SHA256 dxc-linux "}) {
      const std::string rows = "cmake/settings/tools.cmake";
      ExpectFound(DownloadsWithoutADigest, Planted(Checkout(), rows, word, word + "x"), rows, "https://");
    }
    ExpectFound(
      DownloadsWithoutADigest,
      Planted(Checkout(), kDependencies, "", "\nset(_scfa_new_url https://a.b/c-1.2.zip)\n"),
      kDependencies,
      "https://"
    );
  }

  /**
   * Git leaves the patches as they are: the digest of an unpacked download counts them byte for byte.
   */
  Breaches PatchesThatGitChanges(
    const Texts& texts
  )
  {
    const auto attributes = texts.find(".gitattributes");
    static const std::regex kept(R"((^|\n)dependencies/patches/\S+ -text)");
    if (attributes != texts.end() && std::regex_search(attributes->second, kept)) {
      return {};
    }
    return {
      {".gitattributes",
       1,
       "nothing says `dependencies/patches/*.patch -text`",
       "on Windows Git would change their line ends, and they would no longer apply",
       "Put the line back"}
    };
  }

  TEST(
    SharedCacheRules,
    GitLeavesThePatchesAsTheyAre
  )
  {
    ExpectKept(PatchesThatGitChanges);
  }

  TEST(
    SharedCacheRules,
    GitLeavesThePatchesAsTheyAre_FindsWhenItDoesNot
  )
  {
    ExpectFound(
      PatchesThatGitChanges, Planted(Checkout(), ".gitattributes", " -text", " text"), ".gitattributes", "-text"
    );
  }

  /**
   * Git leaves out each folder that the configure makes for a download (cmake/deps/dependencies.cmake).
   */
  Breaches DownloadsThatGitShows(
    const Texts& texts
  )
  {
    std::set<std::string> ignored;
    if (const auto ignore = texts.find(".gitignore"); ignore != texts.end()) {
      for (const auto& [number, line] : Lines(ignore->second)) {
        ignored.insert(line);
      }
    }
    Breaches breaches;
    for (const Command& command : CommandsOf(texts, R"(cmake/deps/dependencies\.cmake)")) {
      if (command.name != "scfa_dependency_download") {
        continue;
      }
      const std::string folder = "dependencies/" + command.At(0) + "/";
      if (!ignored.contains(folder)) {
        breaches.push_back(
          {command.file,
           command.line,
           "no line of .gitignore says " + folder,
           "after a configure `git status` would show it as new, and `git add -A` would take all its files",
           "Add that line to .gitignore"}
        );
      }
    }
    return breaches;
  }

  TEST(
    SharedCacheRules,
    GitLeavesOutEveryDownload
  )
  {
    ExpectKept(DownloadsThatGitShows);
  }

  TEST(
    SharedCacheRules,
    GitLeavesOutEveryDownload_FindsOneThatItShows
  )
  {
    ExpectFound(
      DownloadsThatGitShows,
      Planted(Checkout(), ".gitignore", "dependencies/libplum/\n", ""),
      kDependencies,
      "dependencies/libplum/"
    );
  }

  // ---- Built once: every program, SDK and source that a command names is in the key ----

  struct OnceCall
  {
    Command command;
    std::map<std::string, std::vector<std::string>> words; ///< by keyword
  };

  std::vector<OnceCall> OnceCalls(
    const Texts& texts
  )
  {
    static const std::set<std::string> keywords{
      "NAME", "TITLE", "FOLDER", "FILES", "COMMAND", "ENVIRONMENT", "INPUTS", "ASK", "CROSS"
    };
    std::vector<OnceCall> calls;
    for (const Command& command : CommandsOf(texts, R"((cmake|tests)/.*(\.cmake|CMakeLists\.txt)|CMakeLists\.txt)")) {
      if (command.name != "scfa_build_once") {
        continue;
      }
      OnceCall call{command, {}};
      std::string keyword;
      for (const Word& word : command.words) {
        if (keywords.contains(word.text)) {
          keyword = word.text;
          call.words[keyword];
        } else if (!keyword.empty()) {
          call.words[keyword].push_back(word.text);
        }
      }
      calls.push_back(std::move(call));
    }
    return calls;
  }

  /**
   * The words with all that the file puts into the variables they name.
   */
  std::set<std::string> Expanded(
    const Commands& commands,
    const std::vector<std::string>& words
  )
  {
    static const std::regex reference(R"(\$\{(\w+)\})");
    std::set<std::string> all;
    std::vector<std::string> next = words;
    while (!next.empty()) {
      const std::string word = next.back();
      next.pop_back();
      if (!all.insert(word).second) {
        continue;
      }
      for (std::sregex_iterator it(word.begin(), word.end(), reference), end; it != end; ++it) {
        const std::string name = (*it)[1].str();
        for (const Command& command : commands) {
          const bool sets = command.name == "set" && command.At(0) == name;
          const bool adds = (command.name == "list" || command.name == "file") && command.At(1) == name;
          if (sets || adds) {
            for (const Word& more : command.words) {
              next.push_back(more.text);
            }
          }
          // foreach(<name>... IN LISTS <list>...) and cmake_path(GET <path> <part> <name>) give it what another one
          // has.
          if (command.name == "foreach") {
            const auto in = std::ranges::find(command.words, "IN", &Word::text);
            if (std::any_of(command.words.begin(), in, [&](const Word& loop) {
              return loop.text == name;
            })) {
              for (auto more = in; more != command.words.end(); ++more) {
                next.push_back("${" + more->text + "}");
                next.push_back(more->text);
              }
            }
          } else if (command.name == "cmake_path" && command.At(0) == "GET" && command.words.back().text == name) {
            next.push_back("${" + command.At(1) + "}");
          }
        }
      }
    }
    return all;
  }

  Breaches ToolsThatDoNotCount(
    const Texts& texts
  )
  {
    // Programs, the SDK, and folders of sources. What only starts others or runs them side by side changes no result.
    static const std::regex tool(
      R"(\$\{(\w*(_COMPILER|_EXECUTABLE|_COMMAND|_AR|_RANLIB|_NM|_LINKER|_SYSROOT|_sdk))\}|)"
      R"(\$\{(SCFA_MAKE|_scfa_ffmpeg|_scfa_ui_dir)\})"
      R"(|\$\{SCFA_DEPENDENCIES_DIR\}/[A-Za-z0-9_-]+|/usr/bin/[a-z0-9]+)"
    );
    Breaches breaches;
    for (const OnceCall& call : OnceCalls(texts)) {
      Commands around;
      for (const std::string& file : std::set<std::string>{call.command.file, "cmake/deps/once-macos.cmake"}) {
        around.append_range(CMakeCommands(texts, file));
      }
      const auto words = [&](const char* const keyword) {
        const auto found = call.words.find(keyword);
        return Expanded(around, found == call.words.end() ? std::vector<std::string>{} : found->second);
      };
      const auto breach = [&](const std::string& what, const std::string& why, const std::string& todo) {
        breaches.push_back({call.command.file, call.command.line, call.command.At(0) + ": " + what, why, todo});
      };
      std::set<std::string> counts = words("INPUTS");
      counts.merge(words("ASK"));
      const auto known = [&](const std::string& name) {
        return std::ranges::any_of(counts, [&](const std::string& word) {
          return word.contains(name);
        });
      };
      const bool cross = call.words.contains("CROSS");
      bool compiles = cross; // the toolchain file can name the compiler in place of the command
      std::set<std::string> told;
      for (const std::string& word : words("COMMAND")) {
        for (std::sregex_iterator it(word.begin(), word.end(), tool), end; it != end; ++it) {
          std::string name = it->str();
          name = name == "${CMAKE_CXX_COMPILER}" ? "${CMAKE_C_COMPILER}" : name; // one program with two names
          name = name == "${CMAKE_OSX_SYSROOT}" ? "${_scfa_macos_sdk}" : name;
          if (cross && name == "${_scfa_macos_sdk}") {
            continue; // expanded from the file-wide options list; only macOS sets it
          }
          compiles = compiles || name == "${CMAKE_C_COMPILER}";
          if (!known(name) && told.insert(name).second) {
            breach(
              "its commands name " + name + ", which is not in its key",
              "after an update of it, every checkout still gets the files that the old one made",
              "Add it to INPUTS, so that its content counts, or to ASK, so that its version does"
            );
          }
        }
      }
      if (compiles) {
        if (!call.words.contains("ENVIRONMENT")) {
          breach(
            "it compiles without ENVIRONMENT",
            "a variable of one user's terminal, such as CFLAGS or CPATH, would "
            "change the files that all checkouts get",
            "Name in ENVIRONMENT the variables that its programs need"
          );
        }
        // The NDK has its compiler, headers and linker in one release, which this file of it names.
        const std::vector<std::string> parts = cross
          ? std::vector<std::string>{"${SCFA_ANDROID_NDK}/source.properties", "${CMAKE_TOOLCHAIN_FILE}"}
          : std::vector<std::string>{"${_scfa_macos_resources}", "${CMAKE_LINKER}"};
        for (const std::string& part : parts) {
          if (!known(part)) {
            breach(
              "it compiles, and " + part + " is not in its key",
              "the compiler takes its own headers and the linker by itself, so no command names them",
              cross ? "Add ${_scfa_android_tools} to INPUTS. CROSS is only for a build with the NDK"
                    : "Add ${_scfa_macos_tools} to INPUTS and `ASK \"${CMAKE_LINKER}\" -v`"
            );
          }
        }
      }
    }
    return breaches;
  }

  TEST(
    SharedCacheRules,
    WhateverABuiltPartIsMadeWithCounts
  )
  {
    ASSERT_GE(OnceCalls(Checkout()).size(), 2U) << "FFmpeg and DXC";
    ExpectKept(ToolsThatDoNotCount);
  }

  TEST(
    SharedCacheRules,
    WhateverABuiltPartIsMadeWithCounts_FindsEachThatDoesNot
  )
  {
    const auto plant = [](
                         const std::string& from,
                         const std::string& to,
                         const std::string& part,
                         const std::string& file = "cmake/deps/ffmpeg/configured.cmake",
                         const std::string& at = "cmake/deps/ffmpeg/configured.cmake"
                       ) {
      ExpectFound(ToolsThatDoNotCount, Planted(Checkout(), file, from, to), at, part);
    };
    const char* const dxc = "cmake/deps/dxc/build.cmake";
    const char* const macos = "cmake/deps/once-macos.cmake";
    plant("ASK \"${SCFA_MAKE}\" --version", "", "${SCFA_MAKE}");
    plant("ASK /usr/bin/python3 --version", "", "/usr/bin/python3", dxc, dxc);
    plant("\"${SCFA_DEPENDENCIES_DIR}/dxc-spirv-tools\" \"", "\"", "dxc-spirv-tools", dxc, dxc);
    plant("ENVIRONMENT ${_scfa_macos_environment}\n    INPUTS", "INPUTS", "without ENVIRONMENT");
    plant("ASK \"${CMAKE_LINKER}\" -v\n    ASK \"${SCFA_MAKE}\"", "ASK \"${SCFA_MAKE}\"", "${CMAKE_LINKER}");
    plant("set(_scfa_macos_tools \"${CMAKE_C_COMPILER}\"", "set(_scfa_macos_tools", "${CMAKE_C_COMPILER}", macos);
    plant(
      "set(_scfa_ffmpeg_nm \"${CMAKE_NM}\")",
      "set(_scfa_ffmpeg_nm \"${CMAKE_STRIP_EXECUTABLE}\")",
      "${CMAKE_STRIP_EXECUTABLE}"
    );
    plant(
      "\"${CMAKE_C_COMPILER_AR}\" \"${CMAKE_C_COMPILER_RANLIB}\"",
      "\"${CMAKE_C_COMPILER_RANLIB}\"",
      "${CMAKE_C_COMPILER_AR}"
    );
  }

} // namespace
