add_executable(arcade_rescue_tests
  test_main.cpp
  test_smoke.cpp
  test_rules.cpp)

target_link_libraries(arcade_rescue_tests PRIVATE arcade_core)
target_include_directories(arcade_rescue_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_compile_options(arcade_rescue_tests PRIVATE ${ARCADE_RESCUE_WARNINGS})

add_test(NAME unit COMMAND arcade_rescue_tests)

# La prueba de assets corre desde la carpeta de build (sin ./assets) y usa la
# variable de entorno que documenta findAsset para localizar los recursos.
set_tests_properties(unit PROPERTIES
  ENVIRONMENT "ARCADE_RESCUE_ASSETS=${PROJECT_SOURCE_DIR}/assets")
