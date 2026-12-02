file(GLOB_RECURSE SEVENPAINT_UI_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)
# An in-source build (flatpak-builder's default) puts AUTOMOC output under the
# source tree; compiling it again would define every moc symbol twice.
list(FILTER SEVENPAINT_UI_SOURCES EXCLUDE REGEX "_autogen/")

qt_add_library(sevenpaint_ui STATIC ${SEVENPAINT_UI_SOURCES})

# Fonts and QSS live in resources/ and are compiled into the UI library.
target_sources(sevenpaint_ui PRIVATE "${CMAKE_SOURCE_DIR}/resources/resources.qrc")

target_include_directories(sevenpaint_ui PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(sevenpaint_ui PUBLIC
    sevenpaint_core
    sevenpaint_platform
    Qt6::Widgets
    Qt6::PrintSupport
    Qt6::Svg
)

if(MSVC)
    target_compile_options(sevenpaint_ui PRIVATE /W4)
else()
    target_compile_options(sevenpaint_ui PRIVATE -Wall -Wextra)
endif()
