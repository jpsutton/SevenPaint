file(GLOB_RECURSE LINPAINT_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

qt_add_library(linpaint_core STATIC ${LINPAINT_CORE_SOURCES})

target_include_directories(linpaint_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(linpaint_core PUBLIC Qt6::Gui)

if(MSVC)
    target_compile_options(linpaint_core PRIVATE /W4)
else()
    target_compile_options(linpaint_core PRIVATE -Wall -Wextra)
endif()
