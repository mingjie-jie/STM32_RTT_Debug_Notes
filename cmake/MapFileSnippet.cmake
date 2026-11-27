# Include this file AFTER add_executable() has created the target.
# Change RTT_MAP_TARGET to the exact first argument of add_executable().
# Requires CMake 3.13+.

set(RTT_MAP_TARGET "H723_RTT_TEXT")

if(NOT TARGET "${RTT_MAP_TARGET}")
    message(FATAL_ERROR
        "RTT_MAP_TARGET='${RTT_MAP_TARGET}' is not a CMake target. "
        "Use the exact target name from add_executable()."
    )
endif()

target_link_options("${RTT_MAP_TARGET}" PRIVATE
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/${RTT_MAP_TARGET}.map"
    "-Wl,--cref"
)

# Example:
# add_executable(H723_RTT_TEXT ${SOURCES})
# include(cmake/MapFileSnippet.cmake)
#
# If your target is named firmware (even if the output file is firmware.elf),
# set RTT_MAP_TARGET to "firmware".
