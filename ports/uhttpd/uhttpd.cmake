# OpenWrt's uhttpd web server for A/UX, without TLS, Lua, ucode or ubus,
# packaged as ${AUX_PORTS_DIR}/uhttpd-VERSION-aux.tar (and .tar.Z): unpack it
# on the A/UX machine and run "sh install.sh" as root.

set(UHTTPD_COMMIT 93b05e0b65d91c23c5aa8fdde378df1f174ec71d)
set(UHTTPD_VERSION 2026.11.05)

file(GLOB UHTTPD_PATCH_FILES ${CMAKE_CURRENT_LIST_DIR}/patches/*.patch)
list(SORT UHTTPD_PATCH_FILES)
list(JOIN UHTTPD_PATCH_FILES "|" UHTTPD_PATCH_LIST)

set(UHTTPD_PKG uhttpd-${UHTTPD_VERSION}-aux)
set(UHTTPD_PKG_DIR ${AUX_PORTS_DIR}/${UHTTPD_PKG})

ExternalProject_Add(uhttpd
    GIT_REPOSITORY https://git.openwrt.org/project/uhttpd.git
    GIT_TAG ${UHTTPD_COMMIT}
    UPDATE_DISCONNECTED TRUE
    PATCH_COMMAND ${CMAKE_COMMAND} -DPATCH=${PATCH_PROGRAM} "-DPATCHES=${UHTTPD_PATCH_LIST}"
        -P ${CMAKE_SOURCE_DIR}/cmake/ApplyPatches.cmake
    # libjson_script needs libubox after it, so it goes at the end of the link
    CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${AUX_PREFIX}/cmake/m68k-apple-aux.toolchain.cmake
               -DTLS_SUPPORT=OFF -DLUA_SUPPORT=OFF -DUBUS_SUPPORT=OFF -DUCODE_SUPPORT=OFF
               -Dubox_include_dir=${AUX_PORTS_STAGE}/include
               -Dubox=${AUX_PORTS_STAGE}/lib/libubox.a
               -Djson_script=${AUX_PORTS_STAGE}/lib/libjson_script.a
               -Dblobmsg_json=${AUX_PORTS_STAGE}/lib/libblobmsg_json.a
               -Dlibjson=${AUX_PORTS_STAGE}/lib/libjson-c.a
               -DCMAKE_C_STANDARD_LIBRARIES=${AUX_PORTS_STAGE}/lib/libubox.a
    INSTALL_COMMAND ${CMAKE_COMMAND} -E make_directory
            ${UHTTPD_PKG_DIR}/root/usr/local/sbin ${UHTTPD_PKG_DIR}/root/usr/local/www
        COMMAND ${CMAKE_COMMAND} -E copy <BINARY_DIR>/uhttpd ${UHTTPD_PKG_DIR}/root/usr/local/sbin/
        COMMAND ${CMAKE_COMMAND} -E copy ${CMAKE_CURRENT_LIST_DIR}/index.html
            ${UHTTPD_PKG_DIR}/root/usr/local/www/
    DEPENDS libubox
)
aux_package(uhttpd ${UHTTPD_PKG} ${CMAKE_CURRENT_LIST_DIR}/install.sh)
ExternalProject_Add_StepDependencies(uhttpd patch ${UHTTPD_PATCH_FILES})
ExternalProject_Add_StepDependencies(uhttpd install ${CMAKE_CURRENT_LIST_DIR}/index.html)
