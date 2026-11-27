# json-c, a static library in ${AUX_PORTS_STAGE} for other ports (libubox).

set(JSONC_VERSION 0.19)
set(JSONC_SHA256 37ad0249902e301bd9052bf712e511fcc6acff4ecaad4b5900aad9ce564e26de)

ExternalProject_Add(json-c
    URL https://s3.amazonaws.com/json-c_releases/releases/json-c-${JSONC_VERSION}.tar.gz
    URL_HASH SHA256=${JSONC_SHA256}
    DOWNLOAD_DIR ${AUX_DOWNLOAD_DIR}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${AUX_PREFIX}/cmake/m68k-apple-aux.toolchain.cmake
               -DCMAKE_BUILD_TYPE=MinSizeRel
               -DCMAKE_INSTALL_PREFIX=${AUX_PORTS_STAGE}
               -DBUILD_SHARED_LIBS=OFF -DBUILD_APPS=OFF -DBUILD_TESTING=OFF
               -DDISABLE_WERROR=ON
    DEPENDS runtime
)
