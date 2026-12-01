# Optional regeneration of the committed application icons.
#
# The .ico and .icns files in resources/ are checked in, so normal builds never
# need ImageMagick. Run `cmake --build <dir> --target linpaint-icons` to refresh
# them from flatpak/io.github.jpsutton.Linpaint.svg. The target does nothing
# (and never fails the build) when the tools are missing.

function(linpaint_add_icon_target)
    find_program(LINPAINT_MAGICK_EXECUTABLE NAMES magick convert)
    find_package(Python3 COMPONENTS Interpreter QUIET)

    if(NOT LINPAINT_MAGICK_EXECUTABLE OR NOT Python3_Interpreter_FOUND)
        message(STATUS "ImageMagick or Python 3 not found; keeping the committed app icons")
        add_custom_target(linpaint-icons
            COMMAND ${CMAKE_COMMAND} -E echo "ImageMagick or Python 3 not found; app icons not regenerated"
            COMMENT "App icon regeneration skipped"
        )
        return()
    endif()

    set(LINPAINT_ICON_SVG "${CMAKE_SOURCE_DIR}/flatpak/io.github.jpsutton.Linpaint.svg")
    set(LINPAINT_ICON_OUT "${CMAKE_SOURCE_DIR}/resources")

    add_custom_target(linpaint-icons
        COMMAND ${Python3_EXECUTABLE} "${CMAKE_SOURCE_DIR}/cmake/generate_icons.py"
                "${LINPAINT_ICON_SVG}" "${LINPAINT_ICON_OUT}" "${LINPAINT_MAGICK_EXECUTABLE}"
        BYPRODUCTS "${LINPAINT_ICON_OUT}/linpaint.ico" "${LINPAINT_ICON_OUT}/linpaint.icns"
        COMMENT "Regenerating resources/linpaint.ico and resources/linpaint.icns"
        VERBATIM
    )
endfunction()
