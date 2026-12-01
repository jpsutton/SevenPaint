cmake_minimum_required(VERSION 3.21)

project(linpaint VERSION 7.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Widgets PrintSupport Svg DBus)

qt_standard_project_setup()

include(CTest)

add_subdirectory(src/core)
add_subdirectory(src/platform)
add_subdirectory(src/ui)

qt_add_executable(linpaint src/app/main.cpp)
target_link_libraries(linpaint PRIVATE linpaint_ui)

set_target_properties(linpaint PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "linpaint"
)

install(TARGETS linpaint
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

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

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
