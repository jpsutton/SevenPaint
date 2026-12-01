# Fails if any ported source still contains a GTK/GDK/GLib/cairo/Pango identifier.
if(NOT DEFINED ROOT)
    message(FATAL_ERROR "ROOT is not set")
endif()

file(GLOB_RECURSE SOURCES
    "${ROOT}/*.h"
    "${ROOT}/*.hpp"
    "${ROOT}/*.cpp"
    "${ROOT}/*.cc"
    "${ROOT}/*.mm"
)

set(FORBIDDEN "gtk_|gdk_|glib|cairo_|pango_|GError|(^|[^A-Za-z0-9_])g_[A-Za-z]")
set(OFFENDERS "")
foreach(source ${SOURCES})
    file(READ "${source}" content)
    if(content MATCHES "${FORBIDDEN}")
        list(APPEND OFFENDERS "${source}")
    endif()
endforeach()

if(OFFENDERS)
    string(REPLACE ";" "\n  " pretty "${OFFENDERS}")
    message(FATAL_ERROR "Legacy toolkit identifiers found in:\n  ${pretty}")
endif()

message(STATUS "No GTK/GDK/GLib/cairo/Pango identifiers in ${ROOT}")
