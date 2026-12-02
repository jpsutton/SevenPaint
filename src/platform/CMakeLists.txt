if(WIN32)
    set(LINPAINT_PLATFORM_SOURCES platform_win.cpp)
elseif(APPLE)
    enable_language(OBJCXX)
    set(LINPAINT_PLATFORM_SOURCES platform_mac.mm)
else()
    set(LINPAINT_PLATFORM_SOURCES platform_linux.cpp)
endif()

qt_add_library(linpaint_platform STATIC
    platform.h
    ${LINPAINT_PLATFORM_SOURCES}
)

target_include_directories(linpaint_platform PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(linpaint_platform PUBLIC Qt6::Core Qt6::Gui)

if(UNIX AND NOT APPLE)
    target_link_libraries(linpaint_platform PUBLIC Qt6::DBus)
endif()
