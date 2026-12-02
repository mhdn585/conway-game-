# Tests de la lógica pura (conway_core): sin OpenGL, sin ventana.
# Se ejecutan con: ctest --test-dir build --output-on-failure

add_executable(test_grid test_grid.cpp)
target_link_libraries(test_grid PRIVATE conway_core)
add_test(NAME grid COMMAND test_grid)

add_executable(test_gridlod test_gridlod.cpp)
target_link_libraries(test_gridlod PRIVATE conway_core)
add_test(NAME gridlod COMMAND test_gridlod)

add_executable(test_camera test_camera.cpp)
target_link_libraries(test_camera PRIVATE conway_core)
add_test(NAME camera COMMAND test_camera)

add_executable(test_menu_input test_menuinput.cpp)
target_link_libraries(test_menu_input PRIVATE conway_core)
add_test(NAME menu_input COMMAND test_menu_input)

add_executable(test_population test_population.cpp)
target_link_libraries(test_population PRIVATE conway_core)
add_test(NAME population COMMAND test_population)

add_executable(test_life test_life.cpp)
target_link_libraries(test_life PRIVATE conway_core)
add_test(NAME life COMMAND test_life)
