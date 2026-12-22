set(_TEST_NAME winui3)

add_executable(${_TEST_NAME}_tests
    winui3_tests.cpp
)

target_compile_definitions(${_TEST_NAME}_tests PRIVATE ORCA_HAS_WINUI3=1)
target_include_directories(${_TEST_NAME}_tests PRIVATE
    ${CMAKE_SOURCE_DIR}/src/slic3r/GUI/WinUI3
)
target_link_libraries(${_TEST_NAME}_tests PRIVATE
    test_common
    libslic3r_gui
    gdiplus
    user32
    gdi32
)

set_target_properties(${_TEST_NAME}_tests PROPERTIES
    FOLDER "Tests"
)

add_test(NAME ${_TEST_NAME}_unit_tests
    COMMAND ${_TEST_NAME}_tests --unit-only
)
add_test(NAME ${_TEST_NAME}_integration_tests
    COMMAND ${_TEST_NAME}_tests --no-interactive
)
set_tests_properties(${_TEST_NAME}_unit_tests ${_TEST_NAME}_integration_tests PROPERTIES
    LABELS "WinUI3;RequiresDisplay"
)

orcaslicer_copy_test_dlls(${_TEST_NAME}_tests)
