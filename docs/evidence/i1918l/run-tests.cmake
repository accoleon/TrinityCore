include_guard(GLOBAL)
function(slice_run_tests)
  add_custom_target(slice-unit-tests
    COMMAND sh -c "cd /build && $<TARGET_FILE:tests> > /build/unit-tests.txt 2>&1; echo exit $? >> /build/unit-tests.txt"
    DEPENDS tests VERBATIM)
  add_dependencies(worldserver slice-unit-tests)
  target_compile_options(tests PRIVATE "SHELL:-include Position.h")
endfunction()
cmake_language(DEFER DIRECTORY ${CMAKE_SOURCE_DIR} CALL slice_run_tests)
