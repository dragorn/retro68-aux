#!/usr/bin/env python3
"""
extract-auxroot.py - copy the A/UX headers and libraries out of a disk image.

  extract-auxroot.py [--part N] [--auxfs PATH] IMAGE [DEST]

IMAGE is a whole-disk image with an Apple partition map (a BlueSCSI
HDnn*.hda file, a dd of an A/UX disk) or a single partition.  Without
--part, the first A/UX FFS partition is used.  DEST (default ./aux-root)
gets lib, usr/lib and usr/include, ready for AUX_SYSROOT_SOURCE.

auxfs is the toolchain's reader for A/UX filesystems; if it hasn't been
built yet, it's built from tools/ into build/auxfs-tool.
"""
import argparse
import os
import re
import shutil
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import auxroot

TOOLS = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(TOOLS)


def find_auxfs(given):
    if given:
        return given
    for c in (shutil.which("auxfs"),
              os.path.join(REPO, "build", "tools", "auxfs"),
              os.path.join(REPO, "build", "toolchain", "bin", "auxfs"),
              os.path.join(REPO, "build", "auxfs-tool", "auxfs")):
        if c and os.access(c, os.X_OK):
            return c
    out = os.path.join(REPO, "build", "auxfs-tool")
    print("building auxfs in %s" % out)
    subprocess.run(["cmake", "-S", TOOLS, "-B", out, "-DCMAKE_BUILD_TYPE=Release"],
                   check=True, stdout=subprocess.DEVNULL)
    subprocess.run(["cmake", "--build", out, "--target", "auxfs"], check=True,
                   stdout=subprocess.DEVNULL)
    return os.path.join(out, "auxfs")


def main():
    ap = argparse.ArgumentParser(
        description="Copy the A/UX headers and libraries out of a disk image.")
    ap.add_argument("--part", type=int, help="partition map entry of the A/UX root")
    ap.add_argument("--auxfs", help="path to the auxfs tool")
    ap.add_argument("image")
    ap.add_argument("dest", nargs="?", default="aux-root")
    a = ap.parse_args()

    if not os.path.isfile(a.image):
        sys.exit("%s: no such file" % a.image)
    cmd = [find_auxfs(a.auxfs)]
    if a.part is not None:
        cmd += ["--part", str(a.part)]
    cmd.append(a.image)

    def auxfs(*args):
        r = subprocess.run(cmd + list(args), stdout=subprocess.PIPE,
                           stderr=subprocess.PIPE, text=True)
        if r.returncode != 0:
            sys.exit("auxfs %s: %s" % (" ".join(args), r.stderr.strip()))
        return r.stdout

    auxroot.check_dest(a.dest)
    for d in auxroot.LIB_DIRS:
        os.makedirs(os.path.join(a.dest, d), exist_ok=True)
        for line in auxfs("ls", "/" + d).splitlines():
            m = re.match(r"^10[0-7]{4} +\d+  (.+)$", line)
            if m and auxroot.wanted(d, m.group(1)):
                auxfs("get", "/%s/%s" % (d, m.group(1)),
                      os.path.join(a.dest, d, m.group(1)))
    auxfs("get", "/" + auxroot.INCLUDE_DIR, os.path.join(a.dest, auxroot.INCLUDE_DIR))
    auxroot.finish(a.dest)


if __name__ == "__main__":
    main()
