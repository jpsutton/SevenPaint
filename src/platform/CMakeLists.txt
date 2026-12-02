if(WIN32)
    set(SEVENPAINT_PLATFORM_SOURCES platform_win.cpp)
elseif(APPLE)
    enable_language(OBJCXX)
    set(SEVENPAINT_PLATFORM_SOURCES platform_mac.mm)
else()
    set(SEVENPAINT_PLATFORM_SOURCES platform_linux.cpp)
endif()

qt_add_library(sevenpaint_platform STATIC
    platform.h
    ${SEVENPAINT_PLATFORM_SOURCES}
)

target_include_directories(sevenpaint_platform PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(sevenpaint_platform PUBLIC Qt6::Core Qt6::Gui)

if(UNIX AND NOT APPLE)
    target_link_libraries(sevenpaint_platform PUBLIC Qt6::DBus)
endif()
