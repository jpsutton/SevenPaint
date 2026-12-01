find_package(Qt6 REQUIRED COMPONENTS Test)

file(GLOB LINPAINT_TEST_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tst_*.cpp")

foreach(test_source ${LINPAINT_TEST_SOURCES})
    get_filename_component(test_name "${test_source}" NAME_WE)
    qt_add_executable(${test_name} ${test_source})
    if(test_name STREQUAL "tst_icons" OR test_name STREQUAL "tst_mainwindow")
        target_link_libraries(${test_name} PRIVATE linpaint_ui Qt6::Test)
    elseif(test_name STREQUAL "tst_platform")
        target_link_libraries(${test_name} PRIVATE linpaint_platform Qt6::Test)
    else()
        target_link_libraries(${test_name} PRIVATE linpaint_core Qt6::Test)
    endif()
    add_test(NAME ${test_name} COMMAND ${test_name})
    set_tests_properties(${test_name} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endforeach()
