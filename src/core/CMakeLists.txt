file(GLOB_RECURSE SEVENPAINT_CORE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)
# An in-source build (flatpak-builder's default) puts AUTOMOC output under the
# source tree; compiling it again would define every moc symbol twice.
list(FILTER SEVENPAINT_CORE_SOURCES EXCLUDE REGEX "_autogen/")

qt_add_library(sevenpaint_core STATIC ${SEVENPAINT_CORE_SOURCES})

target_include_directories(sevenpaint_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/src"
)

target_link_libraries(sevenpaint_core PUBLIC Qt6::Gui)

# The one place the version is set is project() in the top-level CMakeLists.txt.
target_compile_definitions(sevenpaint_core PUBLIC SEVENPAINT_VERSION="${PROJECT_VERSION}")

if(MSVC)
    target_compile_options(sevenpaint_core PRIVATE /W4)
else()
    target_compile_options(sevenpaint_core PRIVATE -Wall -Wextra)
endif()
