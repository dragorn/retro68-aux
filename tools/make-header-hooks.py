#!/usr/bin/env python3
"""
make-header-hooks.py - regenerate patches/aux-headers/0001-libaux-declarations.patch

  tools/make-header-hooks.py AUX_INCLUDE_DIR

AUX_INCLUDE_DIR is an unmodified A/UX /usr/include (the sysroot import leaves
one in BUILD/aux-import/usr/include).  For every runtime/include/auxext/X.h the
patch adds "#include <auxext/X.h>" before the final #endif of the matching A/UX
header (auxext/sys_types.h -> sys/types.h, auxext/arpa_inet.h -> arpa/inet.h).
"""
import difflib
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
AUXEXT = os.path.join(ROOT, "runtime", "include", "auxext")
OUT = os.path.join(ROOT, "patches", "aux-headers", "0001-libaux-declarations.patch")
SUBDIRS = ("sys", "arpa", "netinet")


def header_for(name):
    for d in SUBDIRS:
        if name.startswith(d + "_"):
            return d + "/" + name[len(d) + 1:]
    return name


def main():
    inc = sys.argv[1]
    patch = []
    for name in sorted(os.listdir(AUXEXT)):
        if not name.endswith(".h"):
            continue
        h = header_for(name)
        with open(os.path.join(inc, h), encoding="latin-1", newline="") as f:
            old = f.read().splitlines(keepends=True)
        k = max(i for i, l in enumerate(old) if l.startswith("#endif"))
        if "__" not in old[k] and "_h" not in old[k]:
            sys.exit("%s: last #endif is not the include guard: %r" % (h, old[k]))
        new = old[:k] + ["#include <auxext/%s>\t/* libaux */\n" % name, "\n"] + old[k:]
        diff = difflib.unified_diff(old, new, "a/" + h, "b/" + h, n=3)
        patch.append("diff -ru a/%s b/%s\n" % (h, h) + "".join(diff))
    with open(OUT, "w", encoding="latin-1", newline="") as f:
        f.write("".join(patch))
    print("%d headers hooked -> %s" % (len(patch), os.path.relpath(OUT, ROOT)))


if __name__ == "__main__":
    main()
