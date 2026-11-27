# OpenWrt's libubox (event loop, blobmsg, json_script), static libraries in
# ${AUX_PORTS_STAGE} for uhttpd.  A/UX has no epoll or kqueue, so uloop gets a
# poll() backend (libaux's poll runs on select); udebug needs mmap and is left
# out, and json_script's "regex" expressions never match without <regex.h>.

set(LIBUBOX_COMMIT 184418767364cacbab01525b533a8717d5e117e1)

file(GLOB LIBUBOX_PATCH_FILES ${CMAKE_CURRENT_LIST_DIR}/patches/*.patch)
list(SORT LIBUBOX_PATCH_FILES)
list(JOIN LIBUBOX_PATCH_FILES "|" LIBUBOX_PATCH_LIST)

ExternalProject_Add(libubox
    GIT_REPOSITORY https://git.openwrt.org/project/libubox.git
    GIT_TAG ${LIBUBOX_COMMIT}
    UPDATE_DISCONNECTED TRUE
    PATCH_COMMAND ${CMAKE_COMMAND} -DPATCH=${PATCH_PROGRAM} "-DPATCHES=${LIBUBOX_PATCH_LIST}"
        -P ${CMAKE_SOURCE_DIR}/cmake/ApplyPatches.cmake
    CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${AUX_PREFIX}/cmake/m68k-apple-aux.toolchain.cmake
               -DCMAKE_BUILD_TYPE=MinSizeRel
               -DBUILD_LUA=OFF -DBUILD_EXAMPLES=OFF
               # pkg-config finds json-c.pc through CMAKE_PREFIX_PATH
               -DCMAKE_PREFIX_PATH=${AUX_PORTS_STAGE}
               -Djson=${AUX_PORTS_STAGE}/lib/libjson-c.a
    # only the static libraries: A/UX has no shared ones
    BUILD_COMMAND ${CMAKE_COMMAND} --build <BINARY_DIR>
        --target ubox-static blobmsg_json-static json_script-static
    INSTALL_COMMAND ${CMAKE_COMMAND} -DSOURCE=<SOURCE_DIR> -DBINARY=<BINARY_DIR>
        -DSTAGE=${AUX_PORTS_STAGE} -P ${CMAKE_CURRENT_LIST_DIR}/install.cmake
    DEPENDS json-c
)
ExternalProject_Add_StepDependencies(libubox patch ${LIBUBOX_PATCH_FILES})
