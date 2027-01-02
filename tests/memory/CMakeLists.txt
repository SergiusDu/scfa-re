# x86 allocator bounds on real reservations. The cases live in Global.cpp's own
# object (AllocatorBoundsNative.inl), so every Windows x86 build compiles them.
#
#   cmake --build --preset clang-x86-release --target scfa_allocator_bounds_tests
#   ctest --test-dir build/clang-x86-release -R "^allocator_bounds_"
function(scfa_link_allocator_bounds_tests)
  target_link_libraries(scfa_allocator_bounds_tests PRIVATE scfa_engine_whole gtest_main)
  target_link_options(scfa_allocator_bounds_tests PRIVATE -Wl,--large-address-aware)
endfunction()
function(scfa_mark_allocator_bounds_test name)
  scfa_test_starts(${name} scfa_allocator_bounds_tests)
  set_tests_properties(${name} PROPERTIES RUN_SERIAL TRUE)
endfunction()
if(WIN32 AND SCFA_TARGET_ARCH STREQUAL "x86")
  add_executable(scfa_allocator_bounds_tests EXCLUDE_FROM_ALL AllocatorBoundsNative.cpp)
  scfa_link_allocator_bounds_tests()
  foreach(_case IN ITEMS Normal Low High Map Separate)
    string(TOLOWER "${_case}" _name)
    add_test(NAME allocator_bounds_${_name} COMMAND scfa_allocator_bounds_tests --gtest_filter=AllocatorBounds.${_case})
    scfa_mark_allocator_bounds_test(allocator_bounds_${_name})
    # Exit 77 is deliberately NOT SKIP_RETURN_CODE: unavailable required evidence fails the gate.
  endforeach()
endif()

include(${CMAKE_CURRENT_LIST_DIR}/LuaArenaTests.cmake)
scfa_register_lua_arena_host_tests()
