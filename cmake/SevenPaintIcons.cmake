# Optional regeneration of the committed application icons.
#
# The .ico and .icns files in resources/ are checked in, so normal builds never
# need ImageMagick. Run `cmake --build <dir> --target sevenpaint-icons` to refresh
# them from flatpak/io.github.jpsutton.SevenPaint.svg. The target does nothing
# (and never fails the build) when the tools are missing.

function(sevenpaint_add_icon_target)
    find_program(SEVENPAINT_MAGICK_EXECUTABLE NAMES magick convert)
    find_package(Python3 COMPONENTS Interpreter QUIET)

    if(NOT SEVENPAINT_MAGICK_EXECUTABLE OR NOT Python3_Interpreter_FOUND)
        message(STATUS "ImageMagick or Python 3 not found; keeping the committed app icons")
        add_custom_target(sevenpaint-icons
            COMMAND ${CMAKE_COMMAND} -E echo "ImageMagick or Python 3 not found; app icons not regenerated"
            COMMENT "App icon regeneration skipped"
        )
        return()
    endif()

    set(SEVENPAINT_ICON_SVG "${CMAKE_SOURCE_DIR}/flatpak/io.github.jpsutton.SevenPaint.svg")
    set(SEVENPAINT_ICON_OUT "${CMAKE_SOURCE_DIR}/resources")

    add_custom_target(sevenpaint-icons
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_SOURCE_DIR}/cmake/generate_icons.py"
                "${SEVENPAINT_ICON_SVG}" "${SEVENPAINT_ICON_OUT}" "${SEVENPAINT_MAGICK_EXECUTABLE}"
        BYPRODUCTS "${SEVENPAINT_ICON_OUT}/sevenpaint.ico" "${SEVENPAINT_ICON_OUT}/sevenpaint.icns"
        COMMENT "Regenerating resources/sevenpaint.ico and resources/sevenpaint.icns"
        VERBATIM
    )
endfunction()
