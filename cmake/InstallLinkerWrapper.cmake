# Replace PREFIX/bin/TARGET-ld and PREFIX/TARGET/bin/ld with links to
# elf2aux; binutils' real linker stays available as ld.bfd in both places.
# Also installs the A/UX linker script elf2aux passes to ld.bfd.

foreach(v PREFIX TARGET ELF2AUX LDSCRIPT)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "InstallLinkerWrapper: ${v} not set")
    endif()
endforeach()

file(MAKE_DIRECTORY ${PREFIX}/bin ${PREFIX}/${TARGET}/bin ${PREFIX}/${TARGET}/lib)
file(COPY_FILE ${ELF2AUX} ${PREFIX}/bin/elf2aux ONLY_IF_DIFFERENT)
file(CHMOD ${PREFIX}/bin/elf2aux PERMISSIONS
    OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
file(COPY_FILE ${LDSCRIPT} ${PREFIX}/${TARGET}/lib/aux.ld ONLY_IF_DIFFERENT)

foreach(pair "bin/${TARGET}-ld;elf2aux" "${TARGET}/bin/ld;../../bin/elf2aux")
    list(GET pair 0 link)
    list(GET pair 1 dest)
    set(path ${PREFIX}/${link})
    if(IS_SYMLINK ${path})
        file(READ_SYMLINK ${path} current)
        if(current STREQUAL dest)
            continue()
        endif()
    endif()
    if(NOT EXISTS ${path}.bfd)
        message(FATAL_ERROR "${path}.bfd is missing; is binutils installed?")
    endif()
    file(REMOVE ${path})
    file(CREATE_LINK ${dest} ${path} SYMBOLIC)
endforeach()
