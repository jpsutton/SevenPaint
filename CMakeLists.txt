cmake_minimum_required(VERSION 3.21)

project(sevenpaint VERSION 7.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets PrintSupport Svg)
if(UNIX AND NOT APPLE)
    find_package(Qt6 6.8 REQUIRED COMPONENTS DBus)
endif()

qt_standard_project_setup()

# No fused multiply-add contraction: GCC and Clang contract a*b+c on ARM64 by
# default, which rounds differently from x86-64 and moves pixels (the
# airbrush, shape edges). Every platform must draw the same image.
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-ffp-contract=off)
endif()

include(CTest)

include(cmake/SevenPaintIcons.cmake)
include(cmake/SevenPaintDeploy.cmake)

add_subdirectory(src/core)
add_subdirectory(src/platform)
add_subdirectory(src/ui)

add_custom_target(check-no-gtk
    COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR}/src -P ${CMAKE_SOURCE_DIR}/cmake/CheckNoGtk.cmake
    COMMENT "Checking that no GTK/GDK/GLib/cairo/Pango identifiers remain"
    VERBATIM
)

qt_add_executable(sevenpaint src/app/main.cpp)
target_link_libraries(sevenpaint PRIVATE sevenpaint_ui)

set_target_properties(sevenpaint PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "SevenPaint"
    MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.jpsutton.SevenPaint"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_ICON_FILE sevenpaint.icns
)
# SevenPaint.exe and SevenPaint.app; Linux keeps the lowercase command name.
if(WIN32 OR APPLE)
    set_target_properties(sevenpaint PROPERTIES OUTPUT_NAME SevenPaint)
endif()

if(WIN32)
    enable_language(RC)
    configure_file(resources/sevenpaint.rc.in "${CMAKE_CURRENT_BINARY_DIR}/sevenpaint.rc" @ONLY)
    target_sources(sevenpaint PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/sevenpaint.rc")
    # The .rc file refers to sevenpaint.ico by name; the resource compiler
    # searches the include path for it.
    target_include_directories(sevenpaint PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/resources")
elseif(APPLE)
    set_target_properties(sevenpaint PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist.in"
    )
    set_source_files_properties(resources/sevenpaint.icns PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources
    )
    target_sources(sevenpaint PRIVATE resources/sevenpaint.icns)
endif()

sevenpaint_add_icon_target()

install(TARGETS sevenpaint
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

if(UNIX AND NOT APPLE)
    install(FILES flatpak/io.github.jpsutton.SevenPaint.desktop
        DESTINATION share/applications
    )
    install(FILES flatpak/io.github.jpsutton.SevenPaint.metainfo.xml
        DESTINATION share/metainfo
    )
    install(FILES flatpak/io.github.jpsutton.SevenPaint.svg
        DESTINATION share/icons/hicolor/scalable/apps
    )
endif()

# Windows/macOS: run windeployqt/macdeployqt through Qt's deploy script.
sevenpaint_add_deploy_script(sevenpaint)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
