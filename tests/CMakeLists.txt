find_package(Qt6 REQUIRED COMPONENTS Test)

# The tests run on the offscreen platform. On Windows and macOS its font
# database only looks in Qt's own lib/fonts, which Qt no longer ships, so text
# would not be drawn at all; point it at the system fonts.
set(SEVENPAINT_TEST_ENV "QT_QPA_PLATFORM=offscreen")
if(WIN32)
    file(TO_CMAKE_PATH "$ENV{WINDIR}/Fonts" _sevenpaint_fonts)
    list(APPEND SEVENPAINT_TEST_ENV "QT_QPA_FONTDIR=${_sevenpaint_fonts}")
elseif(APPLE)
    list(APPEND SEVENPAINT_TEST_ENV "QT_QPA_FONTDIR=/System/Library/Fonts")
endif()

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
    set_tests_properties(${test_name} PROPERTIES ENVIRONMENT "${SEVENPAINT_TEST_ENV}")
endforeach()

if(TARGET sevenpaint)
    # --convert must work with no display and no platform plugin.
    add_test(NAME app_convert
        COMMAND sevenpaint --convert "${CMAKE_CURRENT_SOURCE_DIR}/fixtures/photo.png"
                "${CMAKE_CURRENT_BINARY_DIR}/convert-smoke.bmp" bmp24)

    add_test(NAME app_selftest COMMAND $<TARGET_FILE:sevenpaint>)
    set_tests_properties(app_selftest PROPERTIES
        ENVIRONMENT "${SEVENPAINT_TEST_ENV};SEVENPAINT_SELFTEST=${CMAKE_CURRENT_BINARY_DIR}/selftest-out;SEVENPAINT_SELFTEST_START=${CMAKE_CURRENT_SOURCE_DIR}/golden/legacy/selftest/00-pattern.png"
    )
endif()
