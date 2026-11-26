file(GLOB TEST_SOURCES CONFIGURE_DEPENDS *.h *.cc)

add_executable(simso_tests ${TEST_SOURCES})
target_link_libraries(simso_tests PRIVATE simso_core doctest::doctest)
target_compile_definitions(simso_tests PRIVATE SIMSO_CASOS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../../casos")
set_target_properties(simso_tests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")

add_test(NAME simso_tests COMMAND simso_tests)
