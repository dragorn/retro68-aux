# dropbear sshd, dbclient, dropbearkey and scp for A/UX (plus sftp-server from
# ports/sftp-server), packaged as
# ${AUX_PORTS_DIR}/dropbear-VERSION-aux.tar (and .tar.Z when the host has
# compress): unpack it on the A/UX machine and run "sh install.sh" as root.
# tools/auxsend.py copies it over when the machine has only telnet.

set(DROPBEAR_VERSION 2026.94)
set(DROPBEAR_SHA256 e098034a843699200c8c977a991fff73159735bf795d5f72ef672c41a6b1ae81)
set(DROPBEAR_PROGRAMS "dropbear dbclient dropbearkey scp")

file(GLOB DROPBEAR_PATCH_FILES ${CMAKE_CURRENT_LIST_DIR}/patches/*.patch)
list(SORT DROPBEAR_PATCH_FILES)
list(JOIN DROPBEAR_PATCH_FILES "|" DROPBEAR_PATCH_LIST)

set(DROPBEAR_PKG dropbear-${DROPBEAR_VERSION}-aux)
set(DROPBEAR_PKG_DIR ${AUX_PORTS_DIR}/${DROPBEAR_PKG})

ExternalProject_Add(dropbear
    URL https://matt.ucc.asn.au/dropbear/releases/dropbear-${DROPBEAR_VERSION}.tar.bz2
    URL_HASH SHA256=${DROPBEAR_SHA256}
    DOWNLOAD_DIR ${AUX_DOWNLOAD_DIR}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    BUILD_IN_SOURCE TRUE
    PATCH_COMMAND ${CMAKE_COMMAND} -DPATCH=${PATCH_PROGRAM} "-DPATCHES=${DROPBEAR_PATCH_LIST}"
            -P ${CMAKE_SOURCE_DIR}/cmake/ApplyPatches.cmake
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_LIST_DIR}/localoptions.h <SOURCE_DIR>/
    # A/UX has no O_NOFOLLOW
    CONFIGURE_COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH}
            "CFLAGS=-Os -DO_NOFOLLOW=0"
        <SOURCE_DIR>/configure --host=${AUX_TARGET} --prefix=/usr/local
            --disable-zlib --disable-pam --enable-static
    BUILD_COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH}
        ${MAKE_PROGRAM} -j${AUX_JOBS} "PROGRAMS=${DROPBEAR_PROGRAMS}"
    INSTALL_COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH}
        ${MAKE_PROGRAM} install "PROGRAMS=${DROPBEAR_PROGRAMS}" DESTDIR=${DROPBEAR_PKG_DIR}/root
    DEPENDS runtime
)

# A/UX's tar reads ustar; files are owned by root:bin, not the builder
find_program(TAR_PROGRAM NAMES gtar tar REQUIRED)
execute_process(COMMAND ${TAR_PROGRAM} --version OUTPUT_VARIABLE TAR_VERSION ERROR_QUIET)
if(TAR_VERSION MATCHES "GNU tar")
    set(DROPBEAR_TAR ${TAR_PROGRAM} --format=ustar --owner=root:0 --group=bin:2 -cf)
else()
    set(DROPBEAR_TAR ${CMAKE_COMMAND} -E env COPYFILE_DISABLE=1 ${TAR_PROGRAM} --format ustar
        --uid 0 --uname root --gid 2 --gname bin)
    if(APPLE)
        list(APPEND DROPBEAR_TAR --no-xattrs --no-mac-metadata)
    endif()
    list(APPEND DROPBEAR_TAR -cf)
endif()

find_program(COMPRESS_PROGRAM compress)
if(COMPRESS_PROGRAM)
    set(DROPBEAR_COMPRESS COMMAND sh -c "${COMPRESS_PROGRAM} -c ${DROPBEAR_PKG}.tar > ${DROPBEAR_PKG}.tar.Z")
endif()
ExternalProject_Add_Step(dropbear package
    COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_LIST_DIR}/install.sh ${DROPBEAR_PKG_DIR}/
    COMMAND ${DROPBEAR_TAR} ${DROPBEAR_PKG}.tar ${DROPBEAR_PKG}
    ${DROPBEAR_COMPRESS}
    WORKING_DIRECTORY ${AUX_PORTS_DIR}
    DEPENDEES install
    DEPENDS ${CMAKE_CURRENT_LIST_DIR}/install.sh
    COMMENT "Packaging ${DROPBEAR_PKG}.tar"
)
ExternalProject_Add_StepDependencies(dropbear patch
    ${CMAKE_CURRENT_LIST_DIR}/localoptions.h ${DROPBEAR_PATCH_FILES})
