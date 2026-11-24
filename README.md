Retro68-AUX
===========

A GCC-based cross-compilation environment for Apple's A/UX 3.x on 68K Macs.
Why? Because A/UX's own C compiler hasn't been updated since the early 1990s,
there's no C++ compiler at all, and modern software expects both.
It is built the same way as [Retro68](https://github.com/autc04/Retro68),
which it borrows its design from, but it targets A/UX's Unix side instead of
the Mac Toolbox.

The A/UX changes to gcc and binutils are kept as patches, separate from the
upstream sources, and are kept as small as possible; what A/UX's own libc
lacks is filled in by a small runtime library instead.

Installing/Building
-------------------

### Prerequisites

- Linux or Mac OS X
- CMake 3.20 or later
- A C and C++ compiler with C++20 support
- make and patch
- Python 3.8 or later and gzip (for the tools that copy files to and from A/UX)
- An internet connection for the first build; gcc, binutils, the GCC
  dependencies (GMP, MPFR, MPC, isl) and the ports are downloaded into
  `downloads/`
- About 5 GB of disk space
- The headers and libraries of an A/UX 3.x installation (3.0.1, 3.1 or 3.1.1)
  with the development files installed; see below
- An ancient Mac running A/UX and/or an emulator.

For Ubuntu Linux, the following should be most of it:

    sudo apt-get install build-essential cmake python3 patch

On a Mac, install the Xcode command line tools, get the homebrew package
manager and:

    brew install cmake

### The A/UX headers and libraries

To compile code for A/UX, you need A/UX's header files and libraries: the
startup files and libraries from `/lib` and `/usr/lib`, and everything in
`/usr/include`. They are Apple's files and the license doesn't allow
redistributing them, so they're not included in this repository.
You copy them out of your own A/UX system instead.

Two tools in `tools/` do this. Both make a directory like this:

    aux-root/
        lib/           crt1.o crt2.o crtn.o libc.a libm.a libposix.a libbsd.a ...
        usr/lib/       libcurses.a libX11.a ... (the other static libraries)
        usr/include/   all of the headers

The directory can go anywhere. `aux-root` at the top of the source tree is
the default, and git ignores it there; just keep it out of the build directory
so that deleting the build doesn't delete it too. Only what the toolchain uses
is copied (startup files, static libraries and headers, but not the `*_s.a`
shared library stubs), and absolute symlinks such as `usr/include/syslog.h`
are rewritten to point inside the copy.

To copy them out of a disk image, such as a BlueSCSI image file, run

    tools/extract-auxroot.py /Volumes/BlueSCSI/HD00_512_aux.hda aux-root

The image can be a whole disk with an Apple partition map (a BlueSCSI
`HDnn*.hda` file, or a `dd` copy of a real A/UX disk) or a single A/UX
partition. The first A/UX filesystem in the partition map is used; if the disk
has more than one, choose with `--part N`. The image is only read, never
changed. The tool reads it with Retro68-AUX's own `auxfs`, and builds that
first (into `build/auxfs-tool`) if you haven't built the toolchain yet.

To copy them from a running A/UX machine, run

    tools/fetch-auxroot.py --host aux.example --user root aux-root

This only needs telnet and a stock A/UX installation: the tool logs in, makes
a compressed tar of the files in `/tmp`, sends it back as `od` output, checks
it with A/UX's `sum` and removes the temporary files again. It asks for the
password unless you give `--password`; `--port` changes the telnet port.
If the machine already runs dropbear (see [Ports](#ports)), ssh is faster:

    tools/fetch-auxroot.py --ssh --host aux.example aux-root
    tools/fetch-auxroot.py --ssh "ssh -p 2222 -i ~/.ssh/aux_key" --host 127.0.0.1 aux-root

You can also skip the copy and point the build straight at a disk or partition
image (see `AUX_SYSROOT_SOURCE` and `AUX_SYSROOT_PARTITION` below), but the copy
is only about 10 MB, and the image doesn't have to stay around.

### Compiling Retro68-AUX

Once you have all the prerequisites, execute these commands from the top level
of the Retro68-AUX directory:

    cmake -S . -B build -DAUX_SYSROOT_SOURCE=$PWD/aux-root
    cmake --build build

The toolchain will be installed in the `toolchain` directory inside the build
directory. All the commands are in `build/toolchain/bin`, so you might want to
add that to your `PATH`.

The A/UX headers and libraries are converted from COFF and copied into the
toolchain's sysroot, `build/toolchain/m68k-apple-aux/sysroot`, and the header
patches are applied there; your `aux-root` directory is only read.

### Build options and recompiling

Building all of Retro68-AUX involves building binutils, gcc and libstdc++, so
the first build takes quite a while. After that, `cmake --build build` only
rebuilds what has changed.

These options can be given to the first `cmake` command as `-DNAME=VALUE`:

| Option                  | Default           | What                                                               |
|-------------------------|-------------------|--------------------------------------------------------------------|
| `AUX_SYSROOT_SOURCE`    | (required)        | the `aux-root` directory, or a disk or partition image             |
| `AUX_SYSROOT_PARTITION` | autodetect        | partition map entry, when the source is a disk image               |
| `CMAKE_INSTALL_PREFIX`  | `build/toolchain` | where the toolchain is installed                                   |
| `AUX_DEFAULT_CPU`       | `68020`           | default `-mcpu`: `68020`, `68030` or `68040`                       |
| `AUX_GCC_PREREQUISITES` | `download`        | GMP/MPFR/MPC/isl: `download` builds them in-tree, `system` uses the host's |
| `AUX_BUILD_LIBSTDCXX`   | `ON`              | build libstdc++                                                    |
| `AUX_BUILD_PORTS`       | `ON`              | build the packages in `ports/`                                     |

To switch to the files from a different A/UX system, make a new copy and run
`cmake` again with the new `AUX_SYSROOT_SOURCE`; the sysroot is imported again
on the next build.

Using Retro68-AUX
-----------------

With `build/toolchain/bin` in your `PATH`:

    m68k-apple-aux-gcc -O2 -o hello samples/hello.c
    m68k-apple-aux-g++ -O2 -std=c++20 -o hellocxx samples/hellocxx.cc

The output is a normal A/UX executable; copy it over and run it. If the A/UX
machine has no network file system and no ssh yet, `tools/auxsend.py` copies a
file to it using nothing but telnet:

    tools/auxsend.py --host aux.example --user root hello /tmp

For CMake projects, use the toolchain file:

    cmake -DCMAKE_TOOLCHAIN_FILE=$PWD/build/toolchain/cmake/m68k-apple-aux.toolchain.cmake ...

A few things work differently from A/UX's own `cc`:

- Programs are built in A/UX's POSIX environment with the BSD and SysV
  extensions visible, so most Unix software compiles as is. `-bsd` and `-svid`
  select A/UX's BSD or SVID compatibility mode instead, like `cc -ZB` and
  `cc -ZS`; `-posix` is strict POSIX.
- C defaults to `gnu17`, because A/UX's headers still declare their functions
  K&R style. C++ code sees the A/UX headers as `extern "C"`.
- Math errors return the C99 results and set `errno`, instead of printing
  SVID-style messages (except with `-svid`, or when the program has its own
  `matherr`).
- `-mcpu=68040` generates 68040 code.
- `-Wl,--keep-elf` also keeps the linked ELF file (`OUTPUT.elf`), for
  `objdump` and `addr2line`.

Ports
-----

The build also makes packages of a few programs for A/UX, in `build/ports`.
Currently there is one: `dropbear-VERSION-aux.tar` (and a smaller `.tar.Z`),
with dropbear's ssh server, the `dbclient` ssh client, `dropbearkey`, `scp`
and OpenSSH's `sftp-server`, so modern `ssh`, `scp` and `sftp` clients work
against A/UX. To install it, copy it over:

    tools/auxsend.py --host aux.example --user root build/ports/dropbear-2026.94-aux.tar.Z /tmp

and then, as root on the A/UX machine:

    cd /tmp
    uncompress dropbear-2026.94-aux.tar.Z
    tar -xf dropbear-2026.94-aux.tar
    cd dropbear-2026.94-aux
    sh install.sh

`install.sh` installs into `/usr/local`, makes a host key in `/etc/dropbear`
and starts the server from `/etc/inittab`. `sh install.sh -u` removes it
again and puts back any files it replaced.

Sample programs
---------------

`samples/` has a few small test programs, built with the toolchain into
`build/samples-prefix/src/samples-build`:

- `hello` and `hellocxx`: hello world in C and C++
- `abitest`: checks the calling convention against A/UX's libc and libaux
- `cxxtest`: checks the parts of libstdc++ that depend on A/UX's libc

Components
----------

Retro68-AUX is an aggregation of various existing free software projects with
a few components added.

Third Party Components:
- binutils 2.47
- gcc 16.2.0
- dropbear 2026.94 (port)
- OpenSSH 10.6p2, for sftp-server (port)

Retro68-AUX-Specific Components:
- coff2elf
- elf2aux
- auxfs
- libaux
- A/UX header patches
- auxsend.py, extract-auxroot.py and fetch-auxroot.py
- QEMU test scripts
- Sample programs

### binutils

One new target platform, `m68k-apple-aux`, based on the `m68k-unknown-elf`
target. The toolchain works in ELF throughout; A/UX's COFF only appears at
the edges, in `coff2elf` and `elf2aux`.

### gcc

- New target platform `m68k-apple-aux`: A/UX's startup files, libraries and
  feature macros, the `-posix`, `-bsd` and `-svid` environments, and A/UX's
  headers read as `extern "C"` in C++.
- A way for a target to choose its default C standard (`gnu17` here).
- libstdc++ configuration for A/UX.
- A libcpp fix, so headers read as `extern "C"` stay that way when they are
  included from other system headers.

### coff2elf

Converts A/UX's COFF objects and archives into ELF, so the libraries and
startup files of an A/UX installation can be linked with modern binutils.
Used when the sysroot is imported.

### elf2aux

A wrapper around the linker; it supplies the A/UX linker script
(`runtime/aux.ld`), invokes the linker, and converts the resulting ELF binary
into a demand-paged A/UX COFF executable.

### auxfs

Reads (and writes) files on A/UX's FFS filesystem in a disk or partition image.
Used to import the sysroot from an image, and by `extract-auxroot.py`.

### libaux

Implementations of the standard library functions A/UX's libc lacks or gets
wrong: `snprintf`, `atexit`, `strtoll`, `fnmatch`, the C99 math and stdlib
functions, the multibyte functions, fixes for `free(NULL)` and
`realloc(NULL, n)`, C99 math error handling, and more. Its extra declarations
are added to A/UX's headers through hooks in `patches/aux-headers`.

### A/UX header patches

`patches/aux-headers` adds the libaux declarations to A/UX's headers (the
patch is generated by `tools/make-header-hooks.py`) and fixes a few headers
for modern gcc and C++. The patches are applied to the copy in the sysroot.

### auxsend.py, extract-auxroot.py and fetch-auxroot.py

Tools for getting files to and from A/UX: `auxsend.py` copies a file to an
A/UX machine over telnet; `extract-auxroot.py` and `fetch-auxroot.py` copy the
headers and libraries the toolchain needs out of a disk image or a running
machine (see above).

### QEMU test scripts

`test/run-qemu.sh WORKDIR` boots an A/UX disk image (`WORKDIR/aux.img`) on
QEMU's Quadra 800 (with the ROM in `WORKDIR/q800.rom`), with telnet on host
port 2323 and ssh on 2222. `test/auxsh.py` runs commands on it over telnet,
and `test/qmon.py` talks to the QEMU monitor.
