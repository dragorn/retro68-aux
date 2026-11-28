# rsync for A/UX, without OpenSSL, xxhash, zstd, lz4, iconv, ACLs or xattrs
# (the bundled zlib and popt are used), packaged as
# ${AUX_PORTS_DIR}/rsync-VERSION-aux.tar (and .tar.Z): unpack it on the A/UX
# machine and run "sh install.sh" as root.  The remote shell defaults to
# dropbear's dbclient.

set(RSYNC_VERSION 3.5.2)
set(RSYNC_SHA256 a10d591825251e070f74c98df3daad195def4ed81b4a2de16169026aea33f6c8)

file(GLOB RSYNC_PATCH_FILES ${CMAKE_CURRENT_LIST_DIR}/patches/*.patch)
list(SORT RSYNC_PATCH_FILES)
list(JOIN RSYNC_PATCH_FILES "|" RSYNC_PATCH_LIST)

set(RSYNC_PKG rsync-${RSYNC_VERSION}-aux)
set(RSYNC_PKG_DIR ${AUX_PORTS_DIR}/${RSYNC_PKG})

ExternalProject_Add(rsync
    URL https://download.samba.org/pub/rsync/src/rsync-${RSYNC_VERSION}.tar.gz
    URL_HASH SHA256=${RSYNC_SHA256}
    DOWNLOAD_DIR ${AUX_DOWNLOAD_DIR}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    BUILD_IN_SOURCE TRUE
    PATCH_COMMAND ${CMAKE_COMMAND} -DPATCH=${PATCH_PROGRAM} "-DPATCHES=${RSYNC_PATCH_LIST}"
        -P ${CMAKE_SOURCE_DIR}/cmake/ApplyPatches.cmake
    CONFIGURE_COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH} CFLAGS=-Os
        <SOURCE_DIR>/configure --host=${AUX_TARGET} --prefix=/usr/local
            --disable-openssl --disable-xxhash --disable-zstd --disable-lz4 --disable-idn
            --disable-md2man --disable-ipv6 --disable-locale --disable-iconv
            --disable-iconv-open --disable-acl-support --disable-xattr-support
            --with-included-popt --with-included-zlib --with-rsh=dbclient
    BUILD_COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH}
        ${MAKE_PROGRAM} -j${AUX_JOBS} rsync
    INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory ${RSYNC_PKG_DIR}/root/usr/local/bin
            ${RSYNC_PKG_DIR}/root/usr/local/share/man/man1
            ${RSYNC_PKG_DIR}/root/usr/local/share/man/man5
        COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/rsync ${RSYNC_PKG_DIR}/root/usr/local/bin/
        COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/rsync.1
            ${RSYNC_PKG_DIR}/root/usr/local/share/man/man1/
        COMMAND ${CMAKE_COMMAND} -E copy <SOURCE_DIR>/rsyncd.conf.5
            ${RSYNC_PKG_DIR}/root/usr/local/share/man/man5/
    DEPENDS runtime
)
aux_package(rsync ${RSYNC_PKG} ${CMAKE_CURRENT_LIST_DIR}/install.sh)
ExternalProject_Add_StepDependencies(rsync patch ${RSYNC_PATCH_FILES})
