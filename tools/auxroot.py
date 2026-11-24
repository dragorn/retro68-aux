"""
auxroot.py - what fetch-auxroot.py and extract-auxroot.py copy out of A/UX.

The result is a directory with the parts of an A/UX root the toolchain needs
(lib, usr/lib, usr/include), for AUX_SYSROOT_SOURCE.
"""
import os
import re
import sys

LIB_DIRS = ("lib", "usr/lib")
INCLUDE_DIR = "usr/include"
REQUIRED = ("lib/crt1.o", "lib/crt2.o", "lib/crtn.o", "lib/libc.a", "lib/libm.a")

# what cmake/ImportSysroot.cmake converts: startup files and static libraries
# (not the shared-library stubs *_s.a)
_CRT = re.compile(r"m?crt[0-9n]\.o$")


def wanted(libdir, name):
    if libdir == "lib" and _CRT.match(name):
        return True
    return name.endswith(".a") and not name.endswith("_s.a")


def fix_links(root):
    """Make absolute symlinks relative to root, so they point inside the copy
    (A/UX's syslog.h is a link to /usr/include/sys/syslog.h)."""
    fixed = 0
    for dirpath, dirnames, filenames in os.walk(root):
        for n in dirnames + filenames:
            p = os.path.join(dirpath, n)
            if not os.path.islink(p):
                continue
            target = os.readlink(p)
            if not target.startswith("/"):
                continue
            rel = os.path.relpath(os.path.join(root, target.lstrip("/")), dirpath)
            os.unlink(p)
            os.symlink(rel, p)
            fixed += 1
    return fixed


def check_dest(dest):
    """DEST must be new or empty, so files from two systems don't mix."""
    if os.path.exists(dest) and (not os.path.isdir(dest) or os.listdir(dest)):
        sys.exit("%s already exists and isn't an empty directory" % dest)
    os.makedirs(dest, exist_ok=True)


def finish(dest):
    missing = [r for r in REQUIRED if not os.path.isfile(os.path.join(dest, r))]
    if missing:
        sys.exit("the copy has no %s; is this an A/UX 3.x root with the "
                 "development files installed?" % ", ".join(missing))
    libs = sum(1 for d in LIB_DIRS for n in os.listdir(os.path.join(dest, d))
               if wanted(d, n))
    headers = sum(len(f) for _, _, f in os.walk(os.path.join(dest, INCLUDE_DIR)))
    links = fix_links(dest)
    print("%s: %d libraries and startup files, %d headers%s" %
          (dest, libs, headers, ", %d absolute links made relative" % links if links else ""))
    print("configure the toolchain with:\n  cmake -S . -B build -DAUX_SYSROOT_SOURCE=%s" %
          os.path.abspath(dest))
