file(GLOB_RECURSE LINPAINT_UI_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

qt_add_library(linpaint_ui STATIC ${LINPAINT_UI_SOURCES})

# Fonts and QSS live in resources/ and are compiled into the UI library.
target_sources(linpaint_ui PRIVATE "${CMAKE_SOURCE_DIR}/resources/resources.qrc")

target_include_directories(linpaint_ui PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(linpaint_ui PUBLIC
    linpaint_core
    linpaint_platform
    Qt6::Widgets
    Qt6::PrintSupport
    Qt6::Svg
)

if(MSVC)
    target_compile_options(linpaint_ui PRIVATE /W4)
else()
    target_compile_options(linpaint_ui PRIVATE -Wall -Wextra)
endif()
