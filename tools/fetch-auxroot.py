#!/usr/bin/env python3
"""
fetch-auxroot.py - copy the A/UX headers and libraries from a running machine.

  fetch-auxroot.py [--host H] [--port P] [--user U] [--password PW] [DEST]
  fetch-auxroot.py --ssh ["ssh -p 2222 ..."] [--host H] [--user U] [DEST]

DEST (default ./aux-root) gets lib, usr/lib and usr/include, ready for
AUX_SYSROOT_SOURCE.

Over telnet nothing is needed on the A/UX side beyond a stock install: the
files are put in a tar in /tmp, compressed, sent back as od -x output,
checked with sum(1) and removed.  With --ssh (dropbear installed), tar's
output comes straight over ssh.  Without --password, the password is asked
for when the login wants one.
"""
import argparse
import io
import os
import re
import shlex
import shutil
import subprocess
import sys
import tarfile
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import auxroot
import auxsend

TMP = "/tmp/auxroot.%d" % os.getpid()


def parse_od(lines):
    """Bytes back from A/UX's od -x: octal offsets, 16-bit words, "*" for
    repeats of the previous line, and the length as the last offset.  The
    offsets have 7 digits and wrap at 2 MB."""
    out = bytearray()
    prev = b""
    repeat = False
    base = last = 0
    for line in lines:
        f = line.split()
        if f == ["*"]:
            repeat = True
            continue
        off = int(f[0], 8)
        if off < last:
            base += 8 ** 7
        last = off
        off += base
        if repeat:
            while len(out) < off:
                out += prev
            repeat = False
        if len(f) == 1:
            # the length; an odd last byte was padded to a whole word
            return bytes(out[:off])
        if len(out) != off:
            raise ValueError("od output out of step at offset %o" % off)
        prev = bytes.fromhex("".join(f[1:]))
        out += prev
    raise ValueError("od output ended without the length")


def stream_od(t, path, size):
    """Run od -x on path and collect its output, with progress."""
    t.send("PS1=''\r\nod -x %s; echo AUXFETCH-END\r\n" % path)
    pending = t.buf.decode("latin-1")
    t.buf = b""
    lines = []
    got = 0
    start = time.time()
    last = 0
    while True:
        *full, pending = pending.split("\n")
        for line in full:
            line = line.strip("\r")
            if line.endswith("AUXFETCH-END"):
                sys.stderr.write("\n")
                t.send("PS1='AUXSEND> '\r\n")
                t.read_until(rb"AUXSEND> $", 60)
                return parse_od(lines)
            if line:
                lines.append(line)
                got += 16
        if time.time() - last > 0.5 and size:
            last = time.time()
            rate = got / max(last - start, 0.001)
            left = max(size - got, 0) / rate if rate else 0
            sys.stderr.write("\r%s: %3d%%  %d:%02d left " %
                             (os.path.basename(path), min(got * 100 // size, 100),
                              left // 60, left % 60))
            sys.stderr.flush()
        d = t.s.recv(65536)
        if not d:
            raise EOFError("connection closed during the transfer")
        pending += t._filter(d).decode("latin-1")


def remote_files(listing):
    """The files to copy, from 'ls lib; echo ==; ls usr/lib' output."""
    files = []
    dirs = iter(auxroot.LIB_DIRS)
    d = next(dirs)
    for name in listing.split():
        if name == "==":
            d = next(dirs)
        elif auxroot.wanted(d, name):
            files.append("%s/%s" % (d, name))
    return files


def fetch_tar(t, files):
    """Make the compressed tar in /tmp and bring it back."""
    # the tty takes at most 256 characters a line, so the list goes in a file
    auxsend.run(t, "rm -f %s.list" % TMP)
    line = []
    for f in files + [auxroot.INCLUDE_DIR]:
        line.append(f)
        if len(" ".join(line)) > 150:
            auxsend.run(t, "echo %s >> %s.list" % (" ".join(line), TMP))
            line = []
    if line:
        auxsend.run(t, "echo %s >> %s.list" % (" ".join(line), TMP))

    print("making a tar of %d libraries and usr/include on the A/UX side" % len(files))
    out, st = auxsend.run(t, "cd / && tar cf %s.tar `cat %s.list`" % (TMP, TMP), 600)
    if st != 0:
        sys.exit("fetch-auxroot: tar failed on A/UX: %s" % out.strip())
    remote = TMP + ".tar"
    _, st = auxsend.run(t, "PATH=$PATH:/usr/ucb compress -f %s" % remote, 600)
    if st == 0:
        remote += ".Z"
    out, _ = auxsend.run(t, "wc -c < %s; sum %s" % (remote, remote))
    f = out.split()
    size, want = int(f[0]), "%s %s" % (f[1], f[2])

    return stream_od(t, remote, size), size, want, remote


def via_telnet(a):
    t = auxsend.connect(a.host, a.port, a.user, a.password)
    out, _ = auxsend.run(t, "cd / && ls lib; echo ==; ls usr/lib")
    files = remote_files(out)

    try:
        data, size, want, remote = fetch_tar(t, files)
    finally:
        try:
            for tmp in (TMP + ".list", TMP + ".tar", TMP + ".tar.Z"):
                auxsend.run(t, "rm -f %s" % tmp)
            t.send("exit\r\n")
            t.wait_closed(15)
        except (OSError, EOFError, TimeoutError):
            pass

    got = "%d %d" % auxsend.sysv_sum(data)
    if len(data) != size or got != want:
        sys.exit("fetch-auxroot: checksum mismatch: A/UX sum says %s, got %s" % (want, got))
    if remote.endswith(".Z"):
        unz = shutil.which("gzip") or shutil.which("uncompress")
        if not unz:
            sys.exit("fetch-auxroot: need gzip or uncompress to unpack the .Z")
        data = subprocess.run([unz, "-dc"], input=data, stdout=subprocess.PIPE,
                              check=True).stdout
    return data


def via_ssh(a):
    ssh = shlex.split(a.ssh) + ["%s@%s" % (a.user, a.host)]
    r = subprocess.run(ssh + ["cd / && ls lib; echo ==; ls usr/lib"],
                       stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, check=True)
    files = remote_files(r.stdout.decode("latin-1"))
    print("copying %d libraries and usr/include over ssh" % len(files))
    r = subprocess.run(ssh + ["cd / && tar cf - %s %s" % (" ".join(files), auxroot.INCLUDE_DIR)],
                       stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, check=True)
    return r.stdout


def unpack(data, dest):
    """Unpack the tar from A/UX, keeping only the expected directories."""
    with tarfile.open(fileobj=io.BytesIO(data)) as tf:
        members = []
        for m in tf.getmembers():
            name = m.name
            while name.startswith("./"):
                name = name[2:]
            name = name.lstrip("/")
            parts = name.split("/")
            if ".." in parts or not any(name == d or name.startswith(d + "/")
                                        for d in auxroot.LIB_DIRS + (auxroot.INCLUDE_DIR,)):
                continue
            m.name = name
            # absolute links point at the host's own files; aim them into dest
            if m.issym() and m.linkname.startswith("/"):
                m.linkname = os.path.relpath(m.linkname.lstrip("/"), os.path.dirname(name) or ".")
            members.append(m)
        tf.extractall(dest, members=members, filter="data")


def main():
    ap = argparse.ArgumentParser(
        description="Copy the A/UX headers and libraries from a running A/UX machine.")
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=23)
    ap.add_argument("--user", default="root")
    ap.add_argument("--password")
    ap.add_argument("--ssh", nargs="?", const="ssh", metavar="CMD",
                    help="use ssh (dropbear) instead of telnet; CMD defaults to ssh")
    ap.add_argument("dest", nargs="?", default="aux-root")
    a = ap.parse_args()

    auxroot.check_dest(a.dest)
    data = via_ssh(a) if a.ssh else via_telnet(a)
    unpack(data, a.dest)
    for d in auxroot.LIB_DIRS:
        os.makedirs(os.path.join(a.dest, d), exist_ok=True)
    auxroot.finish(a.dest)


if __name__ == "__main__":
    main()
