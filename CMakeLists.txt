# Retro68-AUX: a modern GCC/binutils cross toolchain for Apple A/UX 3.x.
#
#   cmake -S . -B build -DAUX_SYSROOT_SOURCE=/path/to/aux-root.img
#   cmake --build build
#
# builds binutils, gcc and the A/UX runtime pieces into CMAKE_INSTALL_PREFIX
# (default: build/toolchain).  AUX_SYSROOT_SOURCE is an A/UX disk or partition
# image, or a directory holding a copy of an A/UX root (lib, usr/lib,
# usr/include); headers and libraries are taken from it.

cmake_minimum_required(VERSION 3.20)
project(Retro68AUX C CXX)
if(POLICY CMP0225)
    cmake_policy(SET CMP0225 NEW)
endif()

include(ExternalProject)
include(ProcessorCount)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED TRUE)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

if(CMAKE_INSTALL_PREFIX_INITIALIZED_TO_DEFAULT)
    set(CMAKE_INSTALL_PREFIX "${CMAKE_BINARY_DIR}/toolchain" CACHE PATH "toolchain install prefix" FORCE)
endif()

set(AUX_TARGET m68k-apple-aux)
set(AUX_PREFIX "${CMAKE_INSTALL_PREFIX}")
set(AUX_TOOLDIR "${AUX_PREFIX}/${AUX_TARGET}")
set(AUX_SYSROOT "${AUX_TOOLDIR}/sysroot")

set(AUX_SYSROOT_SOURCE "" CACHE FILEPATH
    "A/UX disk/partition image, or directory with an A/UX root, to take headers and libraries from")
set(AUX_SYSROOT_PARTITION "" CACHE STRING
    "partition map entry of the A/UX root in AUX_SYSROOT_SOURCE (default: autodetect)")
set(AUX_DOWNLOAD_DIR "${CMAKE_SOURCE_DIR}/downloads" CACHE PATH "where source tarballs are kept")
set(AUX_GCC_PREREQUISITES "download" CACHE STRING
    "gmp/mpfr/mpc/isl for gcc: 'download' (built in-tree) or 'system'")
set_property(CACHE AUX_GCC_PREREQUISITES PROPERTY STRINGS download system)
set(AUX_GCC_LANGUAGES "c,c++" CACHE STRING "languages to enable in gcc")
set(AUX_DEFAULT_CPU "68020" CACHE STRING "default -mcpu (68020, 68030, 68040)")

set(BINUTILS_VERSION 2.47)
set(BINUTILS_SHA256 154ab23b60070e8f27013c22977f1129425d67d1e8acd6e13010e617811e4cff)
set(GCC_VERSION 16.2.0)
set(GCC_SHA256 e6738e29597f733270731aa90600f37ffdc045079dfc27ec7e8192cc81085c3e)

if(NOT AUX_SYSROOT_SOURCE)
    message(FATAL_ERROR "Set AUX_SYSROOT_SOURCE to an A/UX 3.x disk image or root directory.")
endif()
if(NOT EXISTS "${AUX_SYSROOT_SOURCE}")
    message(FATAL_ERROR "AUX_SYSROOT_SOURCE ${AUX_SYSROOT_SOURCE} does not exist.")
endif()

ProcessorCount(AUX_JOBS)
if(AUX_JOBS EQUAL 0)
    set(AUX_JOBS 2)
endif()
find_program(MAKE_PROGRAM NAMES gmake make REQUIRED)
find_program(PATCH_PROGRAM patch REQUIRED)

# Host-side environment for the autotools builds.  On macOS, homebrew's and
# MacPorts' libraries are used when AUX_GCC_PREREQUISITES is "system".
set(AUX_HOST_ENV "")
if(AUX_GCC_PREREQUISITES STREQUAL "system" AND APPLE)
    foreach(p /opt/homebrew /usr/local /opt/local)
        if(EXISTS "${p}/include/gmp.h")
            set(AUX_HOST_ENV CPPFLAGS=-I${p}/include LDFLAGS=-L${p}/lib)
            break()
        endif()
    endforeach()
endif()

##################### host tools

add_subdirectory(tools)

##################### binutils

file(GLOB BINUTILS_PATCH_FILES "${CMAKE_SOURCE_DIR}/patches/binutils/*.patch")
list(SORT BINUTILS_PATCH_FILES)
list(JOIN BINUTILS_PATCH_FILES "|" BINUTILS_PATCH_LIST)

ExternalProject_Add(binutils
    URL https://ftp.gnu.org/gnu/binutils/binutils-${BINUTILS_VERSION}.tar.xz
    URL_HASH SHA256=${BINUTILS_SHA256}
    DOWNLOAD_DIR ${AUX_DOWNLOAD_DIR}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    PATCH_COMMAND ${CMAKE_COMMAND} -DPATCH=${PATCH_PROGRAM} "-DPATCHES=${BINUTILS_PATCH_LIST}"
        -P ${CMAKE_SOURCE_DIR}/cmake/ApplyPatches.cmake
    CONFIGURE_COMMAND ${CMAKE_COMMAND} -E env ${AUX_HOST_ENV}
        <SOURCE_DIR>/configure --target=${AUX_TARGET} --prefix=${AUX_PREFIX}
        --with-sysroot=${AUX_SYSROOT}
        --disable-nls --disable-werror --disable-gdb --disable-gdbserver --disable-sim
        --disable-gprofng --disable-doc --disable-plugins MAKEINFO=true
    BUILD_COMMAND ${MAKE_PROGRAM} -j${AUX_JOBS}
    INSTALL_COMMAND ${MAKE_PROGRAM} install
    USES_TERMINAL_BUILD TRUE
)

# Put elf2aux in front of the real linker, which stays reachable as ld.bfd.
add_custom_target(wrap-ld ALL
    COMMAND ${CMAKE_COMMAND}
        -DPREFIX=${AUX_PREFIX} -DTARGET=${AUX_TARGET}
        -DELF2AUX=$<TARGET_FILE:elf2aux> -DLDSCRIPT=${CMAKE_SOURCE_DIR}/runtime/aux.ld
        -P ${CMAKE_SOURCE_DIR}/cmake/InstallLinkerWrapper.cmake
    DEPENDS binutils elf2aux ${CMAKE_SOURCE_DIR}/runtime/aux.ld
    COMMENT "Installing the elf2aux linker wrapper"
)

##################### A/UX sysroot

file(GLOB_RECURSE AUX_SYSROOT_INPUTS CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/runtime/include/* ${CMAKE_SOURCE_DIR}/patches/aux-headers/*)
add_custom_command(
    OUTPUT ${CMAKE_BINARY_DIR}/sysroot.stamp
    COMMAND ${CMAKE_COMMAND}
        -DSOURCE=${AUX_SYSROOT_SOURCE} -DPARTITION=${AUX_SYSROOT_PARTITION}
        -DSYSROOT=${AUX_SYSROOT} -DSTAGING=${CMAKE_BINARY_DIR}/aux-import
        -DAUXFS=$<TARGET_FILE:auxfs> -DCOFF2ELF=$<TARGET_FILE:coff2elf>
        -DRANLIB=${AUX_PREFIX}/bin/${AUX_TARGET}-ranlib
        -DPATCH=${PATCH_PROGRAM}
        -DHEADER_PATCHES=${CMAKE_SOURCE_DIR}/patches/aux-headers
        -DEXTRA_INCLUDE=${CMAKE_SOURCE_DIR}/runtime/include
        -DMKHEADERS=${AUX_PREFIX}/libexec/gcc/${AUX_TARGET}/${GCC_VERSION}/install-tools/mkheaders
        -DGCC_FIXINC_STAMP=${CMAKE_BINARY_DIR}/gcc-prefix/src/gcc-build/gcc/stmp-fixinc
        -P ${CMAKE_SOURCE_DIR}/cmake/ImportSysroot.cmake
    COMMAND ${CMAKE_COMMAND} -E touch ${CMAKE_BINARY_DIR}/sysroot.stamp
    DEPENDS auxfs coff2elf binutils ${CMAKE_SOURCE_DIR}/cmake/ImportSysroot.cmake ${AUX_SYSROOT_INPUTS}
    COMMENT "Importing the A/UX sysroot from ${AUX_SYSROOT_SOURCE}"
    VERBATIM
)
add_custom_target(sysroot ALL DEPENDS ${CMAKE_BINARY_DIR}/sysroot.stamp)

##################### gcc

file(GLOB GCC_PATCH_FILES "${CMAKE_SOURCE_DIR}/patches/gcc/*.patch")
list(SORT GCC_PATCH_FILES)
list(JOIN GCC_PATCH_FILES "|" GCC_PATCH_LIST)
set(GCC_PREREQUISITES "")
if(AUX_GCC_PREREQUISITES STREQUAL "download")
    set(GCC_PREREQUISITES COMMAND sh -c "test -e gmp || ./contrib/download_prerequisites --no-isl")
endif()

set(GCC_CONFIGURE_ARGS
    --target=${AUX_TARGET} --prefix=${AUX_PREFIX}
    --with-sysroot=${AUX_SYSROOT} --with-native-system-header-dir=/usr/include
    --enable-languages=${AUX_GCC_LANGUAGES} --with-cpu=${AUX_DEFAULT_CPU}
    --disable-multilib --disable-shared --disable-threads --disable-tls
    --disable-nls --disable-lto --disable-plugin --disable-initfini-array
    --disable-libssp --disable-libquadmath --disable-libgomp --disable-libatomic
    --disable-libsanitizer --disable-libvtv --disable-libitm --without-isl --disable-gcov
    --disable-libstdcxx-pch --disable-libstdcxx-verbose
    MAKEINFO=true
)

ExternalProject_Add(gcc
    URL https://ftp.gnu.org/gnu/gcc/gcc-${GCC_VERSION}/gcc-${GCC_VERSION}.tar.xz
    URL_HASH SHA256=${GCC_SHA256}
    DOWNLOAD_DIR ${AUX_DOWNLOAD_DIR}
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    PATCH_COMMAND ${CMAKE_COMMAND} -DPATCH=${PATCH_PROGRAM} "-DPATCHES=${GCC_PATCH_LIST}"
        -P ${CMAKE_SOURCE_DIR}/cmake/ApplyPatches.cmake
        ${GCC_PREREQUISITES}
    CONFIGURE_COMMAND ${CMAKE_COMMAND} -E env ${AUX_HOST_ENV} PATH=${AUX_PREFIX}/bin:$ENV{PATH}
        <SOURCE_DIR>/configure ${GCC_CONFIGURE_ARGS}
    BUILD_COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH}
        ${MAKE_PROGRAM} -j${AUX_JOBS} all-gcc all-target-libgcc
    INSTALL_COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH}
        ${MAKE_PROGRAM} install-gcc install-target-libgcc
    DEPENDS binutils sysroot wrap-ld
    USES_TERMINAL_BUILD TRUE
)

##################### target runtime (libaux) and cmake toolchain file

configure_file(cmake/m68k-apple-aux.toolchain.cmake.in
    ${CMAKE_BINARY_DIR}/m68k-apple-aux.toolchain.cmake @ONLY)
add_custom_target(toolchain-file ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${AUX_PREFIX}/cmake
    COMMAND ${CMAKE_COMMAND} -E make_directory ${AUX_PREFIX}/cmake/Platform
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_BINARY_DIR}/m68k-apple-aux.toolchain.cmake ${AUX_PREFIX}/cmake/
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/cmake/Platform/AUX.cmake ${AUX_PREFIX}/cmake/Platform/
)

ExternalProject_Add(runtime
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/runtime
    CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${AUX_PREFIX}/cmake/m68k-apple-aux.toolchain.cmake
               -DCMAKE_INSTALL_PREFIX=${AUX_TOOLDIR}
               -DCMAKE_BUILD_TYPE=Release
               -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY
    BUILD_ALWAYS TRUE
    DEPENDS gcc toolchain-file
)

##################### libstdc++ (needs libaux for its link tests)

option(AUX_BUILD_LIBSTDCXX "build libstdc++ for the target" ON)
if(AUX_BUILD_LIBSTDCXX)
    ExternalProject_Get_Property(gcc BINARY_DIR)
    ExternalProject_Add_Step(gcc libstdcxx
        COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH}
            ${MAKE_PROGRAM} -j${AUX_JOBS} all-target-libstdc++-v3
        COMMAND ${CMAKE_COMMAND} -E env PATH=${AUX_PREFIX}/bin:$ENV{PATH}
            ${MAKE_PROGRAM} install-target-libstdc++-v3
        WORKING_DIRECTORY ${BINARY_DIR}
        DEPENDEES install
        DEPENDERS ""
        EXCLUDE_FROM_MAIN TRUE
        USES_TERMINAL TRUE
    )
    ExternalProject_Add_StepTargets(gcc libstdcxx)
    add_dependencies(gcc-libstdcxx runtime)
    add_custom_target(libstdcxx ALL DEPENDS gcc-libstdcxx)
endif()

##################### samples / tests

ExternalProject_Add(samples
    SOURCE_DIR ${CMAKE_SOURCE_DIR}/samples
    CMAKE_ARGS -DCMAKE_TOOLCHAIN_FILE=${AUX_PREFIX}/cmake/m68k-apple-aux.toolchain.cmake
               -DCMAKE_BUILD_TYPE=Release
               -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY
    BUILD_ALWAYS TRUE
    INSTALL_COMMAND ""
    DEPENDS runtime
)
if(AUX_BUILD_LIBSTDCXX)
    add_dependencies(samples libstdcxx)
endif()

##################### ports

option(AUX_BUILD_PORTS "build the programs in ports/ for A/UX" ON)
set(AUX_PORTS_DIR "${CMAKE_BINARY_DIR}/ports" CACHE PATH "where port packages are built")
# libraries the ports build for each other
set(AUX_PORTS_STAGE "${AUX_PORTS_DIR}/stage")
if(AUX_BUILD_PORTS)
    include(cmake/AuxPackage.cmake)
    include(ports/dropbear/dropbear.cmake)
    include(ports/sftp-server/sftp-server.cmake)
    include(ports/json-c/json-c.cmake)
    include(ports/libubox/libubox.cmake)
    include(ports/uhttpd/uhttpd.cmake)
    include(ports/rsync/rsync.cmake)
endif()
