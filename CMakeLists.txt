cmake_minimum_required(VERSION 3.21)

project(linpaint VERSION 7.0 LANGUAGES CXX)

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

include(CTest)

include(cmake/LinpaintIcons.cmake)
include(cmake/LinpaintDeploy.cmake)

add_subdirectory(src/core)
add_subdirectory(src/platform)
add_subdirectory(src/ui)

add_custom_target(check-no-gtk
    COMMAND ${CMAKE_COMMAND} -DROOT=${CMAKE_SOURCE_DIR}/src -P ${CMAKE_SOURCE_DIR}/cmake/CheckNoGtk.cmake
    COMMENT "Checking that no GTK/GDK/GLib/cairo/Pango identifiers remain"
    VERBATIM
)

qt_add_executable(linpaint src/app/main.cpp)
target_link_libraries(linpaint PRIVATE linpaint_ui)

set_target_properties(linpaint PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "Paint"
    MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.jpsutton.Linpaint"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
    MACOSX_BUNDLE_ICON_FILE linpaint.icns
)

if(WIN32)
    enable_language(RC)
    configure_file(resources/linpaint.rc.in "${CMAKE_CURRENT_BINARY_DIR}/linpaint.rc" @ONLY)
    target_sources(linpaint PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/linpaint.rc")
    # The .rc file refers to linpaint.ico by name; the resource compiler
    # searches the include path for it.
    target_include_directories(linpaint PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/resources")
elseif(APPLE)
    set_target_properties(linpaint PROPERTIES
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/resources/Info.plist.in"
    )
    set_source_files_properties(resources/linpaint.icns PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources
    )
    target_sources(linpaint PRIVATE resources/linpaint.icns)
endif()

linpaint_add_icon_target()

install(TARGETS linpaint
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

if(UNIX AND NOT APPLE)
    install(FILES linpaint.desktop
        DESTINATION share/applications
        RENAME io.github.jpsutton.Linpaint.desktop
    )
    install(FILES flatpak/io.github.jpsutton.Linpaint.metainfo.xml
        DESTINATION share/metainfo
    )
    install(FILES flatpak/io.github.jpsutton.Linpaint.svg
        DESTINATION share/icons/hicolor/scalable/apps
    )
endif()

# Windows/macOS: run windeployqt/macdeployqt through Qt's deploy script.
linpaint_add_deploy_script(linpaint)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
