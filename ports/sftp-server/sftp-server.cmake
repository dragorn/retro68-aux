# OpenSSH's sftp-server for dropbear's sftp subsystem; it goes into the
# dropbear package as /usr/local/libexec/sftp-server.  Only sftp-server is
# built, without OpenSSL or zlib.

set(OPENSSH_VERSION 10.6p2)
set(OPENSSH_SHA256 9ae44872090cf2f06b3cf9ff147e7f16f309671340763ed2f99248398ae29d5b)

file(GLOB SFTP_SERVER_PATCH_FILES ${CMAKE_CURRENT_LIST_DIR}/patches/*.patch)
list(SORT SFTP_SERVER_PATCH_FILES)
list(JOIN SFTP_SERVER_PATCH_FILES "|" SFTP_SERVER_PATCH_LIST)

ExternalProject_Add(sftp-server
    URL https://cdn.openbsd.org/pub/OpenBSD/OpenSSH/portable/openssh-${OPENSSH_VERSION}.tar.gz
    URL_HASH SHA256=${OPENSSH_SHA256}
    DOWNLOAD_DIR ${AUX_DOWNLOAD_DIR}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    BUILD_IN_SOURCE TRUE
    PATCH_COMMAND ${CMAKE_COMMAND} -DPATCH=${PATCH_PROGRAM} "-DPATCHES=${SFTP_SERVER_PATCH_LIST}"
        -P ${CMAKE_SOURCE_DIR}/cmake/ApplyPatches.cmake
    CONFIGURE_COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH} CFLAGS=-Os
        <SOURCE_DIR>/configure --host=${AUX_TARGET} --prefix=/usr/local
            --without-openssl --with-zlib=no --without-hardening --without-pie
            --without-rpath --without-shadow
    # PICFLAG: A/UX executables can't have a GOT
    BUILD_COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH}
        ${MAKE_PROGRAM} -j${AUX_JOBS} PICFLAG= sftp-server
    INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory
            ${DROPBEAR_PKG_DIR}/root/usr/local/libexec ${DROPBEAR_PKG_DIR}/root/usr/local/share/man/man8
        COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/sftp-server ${DROPBEAR_PKG_DIR}/root/usr/local/libexec/
        COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/sftp-server.8
            ${DROPBEAR_PKG_DIR}/root/usr/local/share/man/man8/
    DEPENDS runtime
)
ExternalProject_Add_StepDependencies(sftp-server patch ${SFTP_SERVER_PATCH_FILES})
ExternalProject_Add_StepDependencies(dropbear package sftp-server)
