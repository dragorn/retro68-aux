# Packaging for ports: aux_package(TARGET NAME INSTALL_SH) adds a "package"
# step to the ExternalProject TARGET that copies INSTALL_SH into
# ${AUX_PORTS_DIR}/NAME and writes ${AUX_PORTS_DIR}/NAME.tar (and NAME.tar.Z
# when the host has compress).  The port installs its files under
# ${AUX_PORTS_DIR}/NAME/root.

# A/UX's tar reads ustar; files are owned by root:bin, not the builder
find_program(TAR_PROGRAM NAMES gtar tar REQUIRED)
execute_process(COMMAND ${TAR_PROGRAM} --version OUTPUT_VARIABLE TAR_VERSION ERROR_QUIET)
if(TAR_VERSION MATCHES "GNU tar")
    set(AUX_PACKAGE_TAR ${TAR_PROGRAM} --format=ustar --owner=root:0 --group=bin:2 -cf)
else()
    set(AUX_PACKAGE_TAR ${CMAKE_COMMAND} -E env COPYFILE_DISABLE=1 ${TAR_PROGRAM} --format ustar
        --uid 0 --uname root --gid 2 --gname bin)
    if(APPLE)
        list(APPEND AUX_PACKAGE_TAR --no-xattrs --no-mac-metadata)
    endif()
    list(APPEND AUX_PACKAGE_TAR -cf)
endif()

find_program(COMPRESS_PROGRAM compress)

function(aux_package target name install_sh)
    set(compress)
    if(COMPRESS_PROGRAM)
        set(compress COMMAND sh -c "${COMPRESS_PROGRAM} -c ${name}.tar > ${name}.tar.Z")
    endif()
    ExternalProject_Add_Step(${target} package
        COMMAND ${CMAKE_COMMAND} -E copy ${install_sh} ${AUX_PORTS_DIR}/${name}/install.sh
        COMMAND ${AUX_PACKAGE_TAR} ${name}.tar ${name}
        ${compress}
        WORKING_DIRECTORY ${AUX_PORTS_DIR}
        DEPENDEES install
        DEPENDS ${install_sh}
        COMMENT "Packaging ${name}.tar"
    )
endfunction()
