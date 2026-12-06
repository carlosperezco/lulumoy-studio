# Pruebas del núcleo y de la línea de comandos. No necesitan pantalla, así que
# también se ejecutan al compilar los paquetes (sbuild, Launchpad).
add_executable(lulumoy_tests test_core.cpp)
target_link_libraries(lulumoy_tests PRIVATE cvcore)
add_test(NAME core COMMAND lulumoy_tests)

# El ejecutable responde sin abrir ventanas.
add_test(NAME cli_version COMMAND lulumoy --version)
set_tests_properties(cli_version PROPERTIES PASS_REGULAR_EXPRESSION "Lulumoy Studio ${PROJECT_VERSION}")
add_test(NAME cli_help COMMAND lulumoy --help)
set_tests_properties(cli_help PROPERTIES PASS_REGULAR_EXPRESSION "Usage")
add_test(NAME cli_list COMMAND lulumoy --list)
set_tests_properties(cli_list PROPERTIES PASS_REGULAR_EXPRESSION "filter\\.convolution")
