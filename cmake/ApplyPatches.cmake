# Apply patches to the current directory, skipping any that are already applied.
#
#   cmake -DPATCH=/usr/bin/patch "-DPATCHES=a.patch|b.patch" -P ApplyPatches.cmake
#
# ExternalProject re-runs the patch step when the list of patches changes; plain
# `patch` would then take an applied patch for a reversed one and undo it.

string(REPLACE "|" ";" PATCHES "${PATCHES}")
foreach(p ${PATCHES})
    execute_process(COMMAND ${PATCH} -p1 -R -f -s --dry-run -i ${p}
        RESULT_VARIABLE reverse OUTPUT_QUIET ERROR_QUIET)
    get_filename_component(name ${p} NAME)
    if(reverse EQUAL 0)
        message(STATUS "already applied: ${name}")
        continue()
    endif()
    execute_process(COMMAND ${PATCH} -p1 -N -f -i ${p}
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "${name} does not apply:\n${out}${err}")
    endif()
    message(STATUS "applied: ${name}")
endforeach()
