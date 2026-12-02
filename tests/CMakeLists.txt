find_package(Qt6 REQUIRED COMPONENTS Test)

file(GLOB SEVENPAINT_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tst_*.cpp")

foreach(test_source ${SEVENPAINT_TEST_SOURCES})
    get_filename_component(test_name "${test_source}" NAME_WE)
    qt_add_executable(${test_name} ${test_source})
    # Console programs: a Windows GUI-subsystem exe has no stdout, so QtTest's
    # report would be lost, and a macOS bundle would hide the binary.
    set_target_properties(${test_name} PROPERTIES WIN32_EXECUTABLE FALSE MACOSX_BUNDLE FALSE)
    if(test_name STREQUAL "tst_icons" OR test_name STREQUAL "tst_mainwindow")
        target_link_libraries(${test_name} PRIVATE sevenpaint_ui Qt6::Test)
    elseif(test_name STREQUAL "tst_platform")
        target_link_libraries(${test_name} PRIVATE sevenpaint_platform Qt6::Test)
    else()
        target_link_libraries(${test_name} PRIVATE sevenpaint_core Qt6::Test)
    endif()
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endforeach()

if(TARGET sevenpaint)
    add_test(NAME app_selftest COMMAND $<TARGET_FILE:sevenpaint>)
    set_tests_properties(app_selftest PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;SEVENPAINT_SELFTEST=${CMAKE_CURRENT_BINARY_DIR}/selftest-out"
    )
endif()
