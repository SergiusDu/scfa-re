# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
# Engine addition: https://github.com/Draiget/scfa-re/issues/1076
#
# What CMake, CTest and Ninja have and this build has no use for, each group with its reason. Somebody has read what each does.
# One that could do something here has a row with a verdict instead: build-and-test.cmake, untried.cmake.
# https://github.com/Draiget/scfa-re/blob/master/docs/development/build/OPTION_ROWS.md#what-nobody-has-looked-at
#
# scfa_no_use_for(<name> "<lists in docs/reference/build-options/known>" "<regular expression for one whole name>"
#   "<why this build has no use for them>" MANUAL "<page>" LIKE <names>)

scfa_no_use_for(told-of-the-system "cmake"
  "AIX|ANDROID|APPLE|BORLAND|BSD|CYGWIN|GHSMULTI|IOS|LINUX|MINGW|MSYS|UNIX|WASI|WIN32|WINCE|WINDOWS_(PHONE|\
STORE)|XCODE(_VERSION)?|MSVC([0-9]+|_IDE|_TOOLSET_VERSION|_VERSION)?|CMAKE_(HOST_[A-Z0-9_]+|\
CL_64|COMPILER_(2005|IS_[A-Z0-9]+)|SYSTEM(_NAME|_VERSION|_PROCESSOR)?|LIBRARY_ARCHITECTURE(_REGEX)?|\
SIZEOF_VOID_P|INTERNAL_PLATFORM_ABI|VS_PLATFORM_[A-Z_]+|EXECUTABLE_SUFFIX(_<LANG>)?|CROSSCOMPILING|\
APPLE_SILICON_PROCESSOR|OSX_(ARCHITECTURES|DEPLOYMENT_TARGET|SYSROOT))"
  "CMake says them, or a toolchain file does by the rows of tools.cmake and support.cmake. No other file sets one"
  MANUAL "cmake/manual/cmake-variables.7.html#variables-that-describe-the-system" LIKE APPLE CMAKE_SYSTEM_NAME)

scfa_no_use_for(told-of-the-compiler "cmake"
  "CMAKE_(<LANG>_(BYTE_ORDER|COMPILER(_ABI|_AR|_RANLIB|_ARCHITECTURE_ID|_FRONTEND_VARIANT|_ID|\
_LINKER.*|_LOADED|_PREDEFINES_COMMAND|_VERSION.*|_TARGET|_EXTERNAL_TOOLCHAIN)?|(IMPLICIT|HOST)_[A-Z_]+|\
LIBRARY_ARCHITECTURE|PLATFORM_ID|SIMULATE_(ID|VERSION)|SIZEOF_DATA_PTR|(LINK|DEVICE_LINK)_MODE|\
LINKER_PREFERENCE.*|EXTENSIONS_DEFAULT|STANDARD_(DEFAULT|LATEST))|(C|CXX)_COMPILE_FEATURES)"
  "CMake finds them out from the compiler that the toolchain files take from tools.cmake"
  MANUAL "cmake/manual/cmake-variables.7.html#variables-for-languages" LIKE "CMAKE_<LANG>_COMPILER_ID")

scfa_no_use_for(told-of-the-run "cmake"
  "CACHE|ENV|(PROJECT|<PROJECT-NAME>)_[A-Z_]+|CMAKE_(ARGC|ARGV0|(BINARY|SOURCE|HOME|CACHEFILE)_DIR(ECTORY)?|\
ROOT|CACHE_[A-Z]+_VERSION|(MAJOR|MINOR|PATCH|TWEAK)_VERSION|VERSION|(CTEST_|CPACK_|EDIT_)?COMMAND|\
CURRENT_[A-Z_]+|(PARENT_LIST|TOOLCHAIN|SCRIPT_MODE)_FILE|LIST_FILE_NAME|MATCH_(<n>|COUNT)|MINIMUM_REQUIRED_VERSION|\
(EXTRA_)?GENERATOR|MAKE_PROGRAM|BUILD_TOOL|CFG_INTDIR|DIRECTORY_LABELS|DL_LIBS|PROJECT_(NAME|\
VERSION.*|DESCRIPTION|HOMEPAGE_URL|COMPAT_VERSION|SPDX_LICENSE)|NOT_USING_CONFIG_FLAGS|ABSOLUTE_DESTINATION_FILES|\
EXPORT_FIND_PACKAGE_NAME)"
  "CMake says them of the configure that runs, and a build reads them"
  MANUAL "cmake/manual/cmake-variables.7.html#variables-that-provide-information" LIKE CMAKE_CURRENT_LIST_DIR PROJECT_NAME)

scfa_no_use_for(told-of-a-thing "cmake-properties"
  "ABSTRACT|ALIASED_TARGET|ALIAS_GLOBAL|(BINARY|SOURCE)_DIR|BUILDSYSTEM_TARGETS|CACHE_VARIABLES|\
CMAKE_(C|CXX|CUDA|HIP|C)_KNOWN_FEATURES|CMAKE_ROLE|(DIS|EN)ABLED_FEATURES|ENABLED_LANGUAGES|\
FILE_SETS?_.*|GENERATOR_IS_MULTI_CONFIG|HAS_CXX|HELPSTRING|IMPORTED.*|IN_TRY_COMPILE|LISTFILE_STACK|\
LOCATION(_<CONFIG>)?|MACROS|MANUALLY_ADDED_DEPENDENCIES|MODIFIED|NAME|PACKAGES_(NOT_)?FOUND|\
PARENT_(DIRECTORY|RULE)|RULES|RULE_VARIABLES|SCOPE|SUBDIRECTORIES|SYMBOLIC|TARGET_(ARCHIVES_MAY_BE_SHARED_LIBS|\
SUPPORTS_SHARED_LIBS)|TESTS|TYPE|VALUE|VARIABLES|ADVANCED|STRINGS|GENERATED|EXTERNAL_OBJECT|\
SOURCE_CONFIGURATORS|BASE_DIRS|SOURCE_DIRS.*|SOURCES|(INTERFACE_)?SOURCE_SETS?.*|LANGUAGE|MEASUREMENT|\
SPDX_LICENSE|DEPRECATION"
  "they say what a target, file, folder or cache entry is. CMake or the command that makes the thing sets them"
  MANUAL "cmake/manual/cmake-properties.7.html#properties-on-targets" LIKE TYPE IMPORTED_LOCATION)

scfa_no_use_for(other-languages "cmake;cmake-properties"
  "(CMAKE_)?(Swift|Fortran|CUDA|HIP|ISPC|CSharp|OBJC|OBJCXX|SYCL|Rust|DOTNET|ASM|MFC|TASKING|WATCOM|\
ADSP|AIX|COMMON_LANGUAGE)_.*|(CMAKE_)?<LANG>_(ICSTAT|PVS_STUDIO|ANDROID_TOOLCHAIN_.*)|CMAKE_(GNUtoMS|\
CLANG_VFS_OVERLAY|APPBUNDLE_PATH)|WIN32_EXECUTABLE_FOR_WATCOM|DEPLOYMENT_[A-Z_]+"
  "they are for languages, compilers and systems that the game is not made with"
  MANUAL "cmake/manual/cmake-variables.7.html#variables-for-languages" LIKE CMAKE_CUDA_ARCHITECTURES Swift_LANGUAGE_VERSION)

scfa_no_use_for(other-generators "cmake;cmake-properties"
  "(CMAKE_)?(VS|XCODE|GHS|FASTBUILD|ECLIPSE|CODEBLOCKS|CODELITE|KATE|SUBLIME_TEXT_2|GLOBAL_AUTO[A-Z]+|\
AUTO[A-Z]+|QT|Qt)_.*|(CMAKE_)?(AUTOGEN|AUTOMOC|AUTORCC|AUTOUIC|FOLDER|XCTEST|DEBUGGER_WORKING_DIRECTORY|\
WINDOWS_KMDF_VERSION)|CMAKE_(MSVCIDE_RUN_PATH|IOS_INSTALL_COMBINED|COLOR_MAKEFILE|VERBOSE_MAKEFILE|\
RULE_MESSAGES|USE_RELATIVE_PATHS|DEPENDS_IN_PROJECT_ONLY|CONFIGURATION_TYPES|DEFAULT_BUILD_TYPE|\
DEFAULT_CONFIGS|CROSS_CONFIGS|GENERATOR_[A-Z]+|DEBUG_TARGET_PROPERTIES)|EchoString|SOURCE_GROUP|\
PROJECT_LABEL|USE_FOLDERS|(PRE|POST)_INSTALL_SCRIPT|PREDEFINED_TARGETS_FOLDER|GENERATOR_FILE_NAME|\
DEBUG_CONFIGURATIONS|RULE_MESSAGES|TARGET_MESSAGES|OSX_ARCHITECTURES_<CONFIG>|(ADDITIONAL_MAKE_)?CLEAN_(FILES|\
NO_CUSTOM)|IMPLICIT_DEPENDS_INCLUDE_TRANSFORM|KEEP_EXTENSION|GLOBAL_DEPENDS_DEBUG_MODE|(CMAKE_)?EXCLUDE_FROM_DEFAULT_BUILD(_<CONFIG>)?|\
LABELS|PROCESSED_BY_AN_IDE"
  "Ninja is the only generator, with one configuration in a folder. These are for others, for editors that keep a \
project of their own, and for Qt"
  MANUAL "cmake/manual/cmake-generators.7.html#ninja-generators" LIKE CMAKE_VS_GLOBALS XCODE_EXPLICIT_FILE_TYPE)

scfa_no_use_for(for-an-installation "cmake;cmake-properties"
  "(CMAKE_)?(INSTALL|STAGING|CPACK|EXPORT_(NAME|PROPERTIES|NO_PACKAGE_REGISTRY|PACKAGE_REGISTRY|\
NO_SYSTEM)|FRAMEWORK)(_.*)?|CMAKE_SKIP_INSTALL_.*|CMAKE_(ERROR|WARN)_ON_ABSOLUTE_INSTALL_DESTINATION|\
(CMAKE_)?(BUILD_WITH_INSTALL_[A-Z_]+|SKIP_INSTALL_[A-Z_]+)|(PUBLIC|PRIVATE)_HEADER|RESOURCE|\
MACOSX_FRAMEWORK_.*|TRANSITIVE_(COMPILE|LINK)_PROPERTIES"
  "nothing is installed: each program is packed by its own list of files (cmake/programs, cmake/launch/release)"
  MANUAL "cmake/manual/cmake-variables.7.html#variables-that-change-behavior" LIKE CMAKE_INSTALL_PREFIX CPACK_ABSOLUTE_DESTINATION_FILES)

scfa_no_use_for(for-a-dashboard "cmake"
  "CTEST_.*|CMAKE_CTEST_ARGUMENTS|BUILD_TESTING"
  "they are for the scripts of a dashboard (ctest -S), which sends its results to a server of CDash. Ours are kept \
and shown by cmake/base/record"
  MANUAL "cmake/manual/ctest.1.html#dashboard-client" LIKE CTEST_SITE)

scfa_no_use_for(for-a-search "cmake;cmake-properties"
  "CMAKE_(FIND_([A-QS-Z][A-Z_]*|ROOT_PATH.*)|(PREFIX|PROGRAM|LIBRARY|INCLUDE|FRAMEWORK|MODULE)_PATH|\
IGNORE(_PREFIX)?_PATH|SYSTEM_[A-Z_]*PATH|(REQUIRE|DISABLE)_FIND_PACKAGE_.*|PKG_CONFIG_.*|MAP_IMPORTED_CONFIG_.*|\
LINK_LIBRARY_SUFFIX|EXTRA_SHARED_LIBRARY_SUFFIXES|NETRC(_FILE)?|NO_SYSTEM_FROM_IMPORTED)|<PackageName>_ROOT|\
FIND_LIBRARY_USE_.*|MAP_IMPORTED_CONFIG_<CONFIG>|NO_SYSTEM_FROM_IMPORTED|SYSTEM"
  "no library is looked for on the computer: each is a row of tools.cmake with its digest"
  MANUAL "cmake/manual/cmake-variables.7.html#variables-that-change-behavior" LIKE CMAKE_FIND_ROOT_PATH CMAKE_PREFIX_PATH)

scfa_no_use_for(how-a-command-is-written "cmake;cmake-properties"
  "CMAKE_<LANG>_(ARCHIVE_.*|ARCHIVER_WRAPPER_FLAG.*|COMPILE_OBJECT|CREATE_.*|LINK_EXECUTABLE|LINKER_WRAPPER_FLAG.*|\
LINK_(DEF_FILE_FLAG|GROUP_.*|LIBRARY_.*|WHAT_YOU_USE_FLAG)|LIBRARY_PATH_FLAG|OUTPUT_EXTENSION|\
SOURCE_FILE_EXTENSIONS|IGNORE_EXTENSIONS|USING_LINKER_.*)|CMAKE_(LINK_(DEF_FILE_FLAG|GROUP_.*|\
LIBRARY_(USING|FILE|FLAG|<FEATURE>).*|INTERFACE_LIBRARIES|WHAT_YOU_USE_CHECK)|(IMPORT|SHARED|\
STATIC)_(LIBRARY|MODULE)_(PREFIX|SUFFIX|ARCHIVE_SUFFIX)|LIBRARY_PATH_FLAG|USER_MAKE_RULES_OVERRIDE.*|\
PLATFORM_NO_VERSIONED_SONAME|SYSROOT.*|TRY_COMPILE_.*|OBJDUMP|AR|RANLIB|NO_BUILTIN_CHRPATH)|\
LINK_LIBRARY_OVERRIDE.*|LINK_INTERFACE_.*|LINKER_LANGUAGE|IMPORT_(PREFIX|SUFFIX)|PREFIX|SUFFIX|\
NO_SONAME|DEFINE_SYMBOL|MACHO_.*|SOVERSION|DLL_NAME_WITH_SOVERSION|CMAKE_DLL_NAME_WITH_SOVERSION|\
PROPAGATE_TOP_LEVEL_INCLUDES_TO_TRY_COMPILE"
  "the files of CMake know this for clang on each system, and the toolchain files name the programs"
  MANUAL "cmake/manual/cmake-toolchains.7.html#cross-compiling" LIKE "CMAKE_<LANG>_LINK_EXECUTABLE")

scfa_no_use_for(for-a-whole-folder "cmake;cmake-properties"
  "CMAKE_<LANG>_(LINK_)?FLAGS(_.*)?|CMAKE_(EXE|SHARED|STATIC|MODULE)_LINKER_FLAGS(_.*)?|CMAKE_<LANG>_(STANDARD_[A-Z_]+|\
EXTENSIONS|VISIBILITY_PRESET)|CMAKE_(INCLUDE_(CURRENT_DIR.*|DIRECTORIES.*)|LINK_DIRECTORIES_BEFORE|\
VISIBILITY_INLINES_HIDDEN|INTERPROCEDURAL_OPTIMIZATION.*|MSVC_DEBUG_INFORMATION_FORMAT|POSITION_INDEPENDENT_CODE)|\
(COMPILE|LINK|STATIC_LIBRARY)_FLAGS(_<CONFIG>)?|COMPILE_DEFINITIONS_<CONFIG>|DEFINITIONS|INCLUDE_REGULAR_EXPRESSION"
  "options for a folder, or as one text: a target gets each option from its row, else nobody can say why it has it"
  MANUAL "cmake/manual/cmake-diagnostics.7.html#diagnostic:CMD_NON_TARGET_DIRECTIVE" LIKE "CMAKE_<LANG>_FLAGS_RELEASE")

scfa_no_use_for(said-at-the-target "cmake;cmake-properties"
  "BUILD_SHARED_LIBS|(CMAKE_)?(<CONFIG>|DEBUG)_POSTFIX|(CMAKE_)?((COMPILE_)?PDB|ARCHIVE|LIBRARY|\
RUNTIME)_(OUTPUT_)?(DIRECTORY|NAME)(_<CONFIG>)?|(<CONFIG>_)?OUTPUT_NAME(_<CONFIG>)?|(CMAKE_)?((EXECUTABLE|\
SHARED_LIBRARY)_)?ENABLE_EXPORTS|(CMAKE_)?MACOSX_(BUNDLE|RPATH)|MACOSX_(BUNDLE_INFO_PLIST|PACKAGE_LOCATION)|\
BUNDLE(_EXTENSION)?|(CMAKE_)?(WIN32_EXECUTABLE|WINDOWS_EXPORT_ALL_SYMBOLS|(BUILD|SKIP|SKIP_BUILD)_RPATH(_USE_ORIGIN)?|\
LINK_SEARCH_(START|END)_STATIC)|VERSION|OSX_ARCHITECTURES|POSITION_INDEPENDENT_CODE|<LANG>_(EXTENSIONS|\
STANDARD_REQUIRED|VISIBILITY_PRESET)|VISIBILITY_INLINES_HIDDEN|INTERPROCEDURAL_OPTIMIZATION(_<CONFIG>)?|\
MSVC_DEBUG_INFORMATION_FORMAT|GNUtoMS|IOS_INSTALL_COMBINED|PRECOMPILE_HEADERS(_REUSE_FROM)?|\
SKIP_PRECOMPILE_HEADERS|C_(STANDARD(_REQUIRED)?|EXTENSIONS)|CXX_STANDARD"
  "the name of a program, its place and its kind stand in its own file in cmake/programs, and its options in rows of \
their own"
  MANUAL "cmake/manual/cmake-properties.7.html#properties-on-targets" LIKE CMAKE_RUNTIME_OUTPUT_DIRECTORY OUTPUT_NAME)

scfa_no_use_for(words-of-a-declaration "cmake-properties"
  "<RULE>_PATTERNS|RULE_PATTERNS|BYPRODUCTS|COMMAND(_<INDEX>|_COUNT|_EXPAND_LISTS)?|COMMENT|COMPATIBLE_INTERFACE_.*|\
(INTERFACE_)?(COMPILE_(DEFINITIONS|FEATURES|OPTIONS)|INCLUDE_DIRECTORIES|LINK_(DEPENDS|DIRECTORIES|\
LIBRARIES|OPTIONS))|INTERFACE_(LINK_LIBRARIES_DIRECT.*|SOURCES|SYSTEM_INCLUDE_DIRECTORIES|PRECOMPILE_HEADERS|\
POSITION_INDEPENDENT_CODE|AUTO[A-Z_]+)|SKIP_AUTO[A-Z]+|WRAP_EXCLUDE|DEPENDS|DEPFILE|EXCLUDE_FROM_ALL|\
GLOBAL|HEADER_FILE_ONLY|OBJECT_(DEPENDS|NAME|OUTPUTS)|OUTPUT(_FILE_SET.*)?|STATIC_LIBRARY_OPTIONS|\
USES_TERMINAL|VERBATIM|WORKING_DIRECTORY|(ADDITIONAL_)?CLEAN_FILES|ADDITIONAL_CLEAN_FILES|CMAKE_(CONFIGURE_DEPENDS|\
TEST_BUILD_DEPENDS)|COST|ENVIRONMENT(_MODIFICATION)?|FIXTURES_.*|FIXTURE_REPEAT_MODE|REQUIRED_FILES|\
FAIL_REGULAR_EXPRESSION|TEST_INCLUDE_FILES?|EXPORT_FIND_PACKAGE_NAME"
  "they hold what the words of a command said. The functions of cmake/base/marks and the commands for targets write \
them, with the reason beside"
  MANUAL "cmake/manual/cmake-properties.7.html#properties-on-targets" LIKE COMMENT COMPILE_OPTIONS)

scfa_no_use_for(sets-of-files "cmake-properties"
  "(INTERFACE_)?(CXX_MODULE|HEADER)_(SETS?|DIRS)(_.*)?|INTERFACE_FILE_SETS_<TYPE>|INDEPENDENT_FILES"
  "no target names its files as a set, and the engine has no modules of C++"
  MANUAL "cmake/command/target_sources.html#file-sets" LIKE HEADER_SETS)

scfa_no_use_for(for-androids-own-projects "cmake;cmake-properties"
  "(CMAKE_)?ANDROID_.*"
  "CMake reads them when it works without the toolchain file of the NDK, or makes a project for Android itself. Ours \
takes that file, and Gradle packs"
  MANUAL "cmake/manual/cmake-toolchains.7.html#cross-compiling-for-android" LIKE CMAKE_ANDROID_NDK)

scfa_no_use_for(right-without-a-word "cmake;cmake-properties"
  "(CMAKE_)?(TLS_(CAINFO|VERIFY|VERSION)|PCH_(WARN_INVALID|INSTANTIATE_TEMPLATES)|(LINK_)?DEPENDS_USE_(COMPILER|\
LINKER)|LINK_DEPENDS_NO_SHARED|MSVC_RUNTIME_CHECKS|SKIP_TEST_(ALL_DEPENDENCY|PREP_TARGETS)|\
SUPPRESS_REGENERATION)|CMAKE_(MAXIMUM_RECURSION_DEPTH|NINJA_OUTPUT_PATH_PREFIX|OBJECT_PATH_MAX)|\
ALLOW_DUPLICATE_CUSTOM_TARGETS"
  "what CMake does without them is what this build wants: a download is checked, an old precompiled header is a \
warning, a test can be built by its name"
  MANUAL "cmake/manual/cmake-variables.7.html#variables-that-control-the-build" LIKE CMAKE_TLS_VERIFY)

scfa_no_use_for(old-ways-of-cmake "cmake;cmake-properties"
  "CMAKE_(POLICY_.*|(WARN|ERROR)_DEPRECATED|BACKWARDS_COMPATIBILITY|TEST_BUILD_DEPENDS)|(EXECUTABLE|\
LIBRARY)_OUTPUT_PATH|RULE_LAUNCH_.*"
  "they keep the behaviour of an older CMake, or were replaced. The least version sets each policy, and \
cmake/base/least.cmake each diagnostic"
  MANUAL "cmake/manual/cmake-diagnostics.7.html#diagnostic:CMD_DEPRECATED" LIKE CMAKE_POLICY_VERSION_MINIMUM)

scfa_no_use_for(ways-into-a-configure "cmake"
  "CMAKE_PROJECT_(<PROJECT-NAME>_INCLUDE(_BEFORE)?|INCLUDE(_BEFORE)?|TOP_LEVEL_INCLUDES)"
  "they put a file of somebody into a configure that no row and no owner knows"
  MANUAL "cmake/variable/CMAKE_PROJECT_INCLUDE.html#variable:CMAKE_PROJECT_INCLUDE" LIKE CMAKE_PROJECT_INCLUDE)

scfa_no_use_for(for-one-who-looks-on "cmake"
  "CMAKE_(MESSAGE_.*|EXECUTE_PROCESS_COMMAND_ECHO)"
  "they change what one person sees of one configure. What happened is in its log and in the record"
  MANUAL "cmake/manual/cmake-variables.7.html#variables-that-change-behavior" LIKE CMAKE_MESSAGE_LOG_LEVEL)

scfa_no_use_for(held-by-other-rows "cmake;cmake-properties"
  "CMAKE_(C|CXX|<LANG>)_STANDARD|CMAKE_C_(STANDARD_REQUIRED|EXTENSIONS)|<LANG>_STANDARD|(CMAKE_)?<LANG>_(COMPILER|\
LINKER)_LAUNCHER|CMAKE_BUILD_TYPE|(CMAKE_)?((COMPILE|LINK)_WARNING_AS_ERROR|MSVC_RUNTIME_LIBRARY)|\
(CMAKE_)?UNITY_.*|SKIP_UNITY_BUILD_INCLUSION"
  "rows about their effect hold them: language (given.cmake), warnings-stop (strict.cmake), the caches, the runtime \
of Windows, sources-together, and modes.cmake"
  MANUAL "cmake/manual/cmake-variables.7.html#variables-for-languages" LIKE CMAKE_CXX_STANDARD UNITY_BUILD_MODE)

scfa_no_use_for(a-test-says-it-by-its-end "cmake-properties"
  "PASS_REGULAR_EXPRESSION|SKIP_(REGULAR_EXPRESSION|RETURN_CODE)|WILL_FAIL|DISABLED|ATTACHED_FILES(_ON_FAIL)?|\
GENERATED_RESOURCE_SPEC_FILE|TIMEOUT(_.*)?"
  "a test passes by its end alone, and none is switched off or ended by a clock (row test-no-limit)"
  MANUAL "cmake/manual/cmake-properties.7.html#properties-on-tests" LIKE WILL_FAIL)

scfa_no_use_for(ctest-help "ctest"
  "--help.*|--version|-H|-h|-help|-usage|/.*|--print-labels|--list-presets.*|--"
  "they print something, or end the list of options"
  MANUAL "cmake/manual/ctest.1.html#view-help" LIKE --help-full)

scfa_no_use_for(ctest-dashboard "ctest"
  "-(A|D|M|T|S|SP|C|O|Q)|--(submit-index|extra-submit|http-header|http1\.0|tomorrow-tag|overwrite|\
group|build-.*|source-dir|test-command|interactive-debug-mode|no-compress-output|collect-instrumentation|\
debug|max-width|no-label-summary|no-subproject-summary|progress|add-notes|script|script-new-process|\
track|dashboard|output-log|output-junit|test-output-(size-(passed|failed)|truncation)|quiet|build-config)"
  "they are for the scripts of a dashboard, for a build that ctest itself starts, or for the look of its report"
  MANUAL "cmake/manual/ctest.1.html#dashboard-client" LIKE --build-and-test)

scfa_no_use_for(told-by-cmake-itself "cmake-options"
  "--(help.*|version|print-config-dir|system-information|list-presets|graphviz=?|find-package|open)|-(h|L|LR|N)"
  "they print something about CMake or a build folder, for a person"
  MANUAL "cmake/manual/cmake.1.html#view-help" LIKE --help-module)

scfa_no_use_for(for-one-who-looks-into-cmake "cmake-options"
  "--(debug-.*|trace.*|log-(context|level=?)|profiling-.*|check-system-vars)"
  "they show what CMake does while somebody looks for a fault of a configure. What each configure took is in the \
record"
  MANUAL "cmake/manual/cmake.1.html#cmdoption-cmake-trace" LIKE --trace-expand)

scfa_no_use_for(weaker-by-an-option "cmake-options"
  "--(compile|link)-no-warning-as-error=?|-W(no-error=?|no-)"
  "they let a warning pass by, which only the files of a library may"
  MANUAL "cmake/manual/cmake.1.html#cmdoption-cmake-compile-no-warning-as-error" LIKE --link-no-warning-as-error)

scfa_no_use_for(another-way-to-configure "cmake-options"
  "--(install.*|project-file|workflow|toolchain|presets-file)|-(A|C|T)"
  "a preset names the generator, the toolchain file and the mode, and scfa starts it. No other way in gives the same \
build"
  MANUAL "cmake/manual/cmake.1.html#cmdoption-cmake-presets-file" LIKE --workflow)

scfa_no_use_for(how-scfa-starts-cmake "cmake-options"
  "--(build|fresh|preset)|-(B|D|E|G|P|S|U|W|Werror)"
  "cmake/launch writes these words itself, each at the step that needs it"
  MANUAL "cmake/manual/cmake.1.html#cmdoption-cmake-preset" LIKE --preset)

scfa_no_use_for(for-one-who-looks-into-the-plan "ninja-tools"
  "browse|graph|targets|rules|query|commands|inputs|multi-inputs|deps|compdb|compdb-targets"
  "they show parts of the plan. The gate and the commands of scfa ask for some of them, and none changes a build"
  MANUAL "ninja/doc/manual.asciidoc#Extra tools" LIKE query)

scfa_no_use_for(the-log-of-ninja "ninja-tools"
  "clean|cleandead|recompact|restat|msvc|wincodepage"
  "Ninja does this by itself when it is needed, CMake asks for it after each configure, or scfa clean deletes the \
folder"
  MANUAL "ninja/doc/manual.asciidoc#Extra tools" LIKE recompact)

scfa_no_use_for(how-scfa-starts-ninja "ninja"
  "-(C|f|j|t|v|d|n)|--(quiet|version|verbose)"
  "cmake --build and cmake/launch write them: the folder, the number of jobs, a tool, the reasons of the steps"
  MANUAL "ninja/doc/manual.asciidoc#Running Ninja" LIKE -C)

scfa_no_use_for(how-tests-are-chosen "ctest"
  "-(E|F|FA|FS|FC|I|L|LE|N|R|U|V|VV|j)|--(presets-file|preset|test-dir|tests-from-file|exclude-from-file|\
rerun-failed|test-timeout|stop-time|timeout|repeat|stop-on-failure)"
  "words of a person who runs some tests, and those that scfa writes itself: folder, number of tests at once, list of \
names"
  MANUAL "cmake/manual/ctest.1.html#run-tests" LIKE --tests-from-file)

scfa_no_use_for(a-limit-by-the-load "ninja"
  "-l"
  "how many steps run at once follows from the processors and the memory (scfa_jobs). Whoever shares this computer with \
another heavy job asks before the start"
  MANUAL "ninja/doc/manual.asciidoc#Running Ninja" LIKE -l)

scfa_no_use_for(read-by-no-code "cmake-properties"
  "REPORT_UNDEFINED_PROPERTIES"
  "only the manual still has it: docs/measurements/BUILD_OPTIONS.md, properties that nobody has declared"
  MANUAL "cmake/prop_gbl/REPORT_UNDEFINED_PROPERTIES.html#prop_gbl:REPORT_UNDEFINED_PROPERTIES" LIKE REPORT_UNDEFINED_PROPERTIES)
