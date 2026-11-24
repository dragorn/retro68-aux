#!/usr/bin/env python3
"""
auxsend.py - copy a file to an A/UX machine over telnet.

  auxsend.py [--host H] [--port P] [--user U] [--password PW] FILE [DEST]

Needs nothing on the A/UX side beyond a stock install: the file is typed into
the shell as echo commands with octal escapes, written through one open file
descriptor, then checked with sum(1) and renamed into place with the local
file's permissions.  DEST defaults to
/tmp/BASENAME; if DEST is a directory the file keeps its name.  Without
--password, the password is asked for when the login wants one.
"""
import argparse
import getpass
import os
import re
import socket
import sys
import time

IAC, DONT, DO, WONT, WILL, SB, SE = 255, 254, 253, 252, 251, 250, 240
ECHO, SGA = 1, 3

# the tty line discipline holds at most 256 characters per line
LINE_MAX = 240


class Telnet:
    def __init__(self, host, port, timeout):
        self.s = socket.create_connection((host, port), timeout=timeout)
        self.s.settimeout(timeout)
        self.buf = b""

    def _filter(self, data):
        out = bytearray()
        i = 0
        while i < len(data):
            c = data[i]
            if c != IAC:
                out.append(c)
                i += 1
                continue
            if i + 1 >= len(data):
                break
            cmd = data[i + 1]
            if cmd in (DO, DONT, WILL, WONT) and i + 2 < len(data):
                opt = data[i + 2]
                if cmd == DO:
                    self.s.sendall(bytes([IAC, WILL if opt == SGA else WONT, opt]))
                elif cmd == WILL:
                    self.s.sendall(bytes([IAC, DO if opt in (ECHO, SGA) else DONT, opt]))
                i += 3
            elif cmd == SB:
                end = data.find(bytes([IAC, SE]), i)
                i = len(data) if end < 0 else end + 2
            elif cmd == IAC:
                out.append(IAC)
                i += 2
            else:
                i += 2
        return bytes(out)

    def read_until(self, pattern, timeout):
        rx = re.compile(pattern)
        deadline = time.time() + timeout
        while True:
            m = rx.search(self.buf)
            if m:
                text = self.buf[:m.end()]
                self.buf = self.buf[m.end():]
                return text
            if time.time() > deadline:
                raise TimeoutError("timed out waiting for %r; got %r" % (pattern, self.buf[-300:]))
            try:
                d = self.s.recv(4096)
            except socket.timeout:
                continue
            if not d:
                raise EOFError("connection closed; got %r" % self.buf[-300:])
            self.buf += self._filter(d)

    def wait_closed(self, timeout):
        deadline = time.time() + timeout
        while time.time() < deadline:
            try:
                if not self.s.recv(4096):
                    return
            except socket.timeout:
                pass

    def send(self, text):
        self.s.sendall(text.encode())


def login(t, user, password):
    t.send(user + "\r\n")
    got = t.read_until(rb"(Password: ?$|[#$%] ?$|TERM = .*$)", 60)
    if got.rstrip().endswith(b"Password:"):
        if password is None:
            password = getpass.getpass("A/UX password for %s: " % user)
        t.send(password + "\r\n")
        got = t.read_until(rb"([#$%] ?$|TERM = .*$|[Ll]ogin incorrect)", 60)
        if re.search(rb"[Ll]ogin incorrect", got):
            sys.exit("auxsend: login incorrect")
    if b"TERM =" in got:
        t.send("vt100\r\n")
        t.read_until(rb"[#$%] ?$", 60)
    t.send("exec /bin/sh\r\n")
    # the stock commands, whatever the user's PATH (some have a BSD sum first)
    t.send("stty -echo; PATH=/bin:/usr/bin; PS1='AUXSEND> '; PS2=''; export PATH PS1 PS2\r\n")
    t.read_until(rb"AUXSEND> $", 60)


def connect(host, port, user, password):
    """Log in and leave an sh with the stock PATH and the AUXSEND> prompt."""
    # telnetd hangs up straight away while an earlier session's pty is
    # still being released
    for tries in range(5):
        t = Telnet(host, port, 5)
        try:
            t.read_until(rb"login: ?$", 60)
            break
        except EOFError:
            if tries == 4:
                raise
            time.sleep(3)
    login(t, user, password)
    return t


def run(t, cmd, timeout=120):
    """Run one command; return its output and exit status."""
    t.send(cmd + "\r\n" + "echo \"AUXSEND-STATUS $?\"\r\n")
    out = t.read_until(rb"AUXSEND-STATUS (\d+)\r?\n", timeout)
    m = re.search(rb"AUXSEND-STATUS (\d+)\r?\n$", out)
    body = out[:m.start()].replace(b"AUXSEND> ", b"").replace(b"\r\n", b"\n")
    t.read_until(rb"AUXSEND> $", 60)
    return body.decode("latin-1"), int(m.group(1))


def sysv_sum(data):
    """What A/UX's sum(1) prints: checksum and 512-byte blocks."""
    s = sum(data)
    s = (s & 0xffff) + (s >> 16)
    s = (s & 0xffff) + (s >> 16)
    return s, (len(data) + 511) // 512


def encode(byte):
    """One byte as it goes inside '...' for the shell's echo."""
    if 0x20 <= byte < 0x7f and byte not in (0x27, 0x5c):
        return chr(byte)
    if byte == 0x5c:
        return "\\\\"
    # always three digits, so a following literal digit isn't taken in
    return "\\0%03o" % byte


def lines(data):
    """echo commands that write data to fd 3."""
    head, tail = "echo '", "\\c'>&3"
    room = LINE_MAX - len(head) - len(tail)
    cur = []
    used = 0
    for b in data:
        e = encode(b)
        if used + len(e) > room:
            yield head + "".join(cur) + tail
            cur, used = [], 0
        cur.append(e)
        used += len(e)
    if cur:
        yield head + "".join(cur) + tail


def quote(s):
    return "'" + s.replace("'", "'\\''") + "'"


def main():
    ap = argparse.ArgumentParser(description="Copy a file to an A/UX machine over telnet.")
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=23)
    ap.add_argument("--user", default="root")
    ap.add_argument("--password")
    ap.add_argument("--window", type=int, default=16,
                    help="lines sent before waiting for the shell to catch up")
    ap.add_argument("file")
    ap.add_argument("dest", nargs="?")
    a = ap.parse_args()

    with open(a.file, "rb") as f:
        data = f.read()
    name = os.path.basename(a.file)

    t = connect(a.host, a.port, a.user, a.password)

    dest = a.dest or "/tmp/" + name
    _, isdir = run(t, "test -d %s" % quote(dest))
    if isdir == 0:
        dest = dest.rstrip("/") + "/" + name
    part = dest + ".part"

    out, st = run(t, "exec 3>%s" % quote(part))
    if st != 0 or out.strip():
        sys.exit("auxsend: can't create %s: %s" % (part, out.strip()))

    # no prompt while sending, so anything printed before an ack is an error
    t.send("PS1=''\r\n")
    cmds = list(lines(data))
    start = time.time()
    for i in range(0, len(cmds), a.window):
        batch = cmds[i:i + a.window]
        ack = "AUXSEND-ACK %d" % i
        t.send("\r\n".join(batch) + "\r\necho %s\r\n" % ack)
        got = t.read_until(re.escape(ack).encode() + rb"\r?\n", 300)
        junk = got[:got.rfind(ack.encode())].replace(b"AUXSEND> ", b"").strip()
        if junk:
            sys.exit("auxsend: error from A/UX: %s" % junk.decode("latin-1"))
        done = min(i + a.window, len(cmds))
        rate = done * 1.0 / max(time.time() - start, 0.001)
        left = (len(cmds) - done) / rate if rate else 0
        sys.stderr.write("\r%s: %3d%%  %d:%02d left " %
                         (name, done * 100 // len(cmds), left // 60, left % 60))
        sys.stderr.flush()
    sys.stderr.write("\n")
    t.send("PS1='AUXSEND> '\r\n")
    t.read_until(rb"AUXSEND> $", 60)

    run(t, "exec 3>&-")
    out, st = run(t, "sum %s" % quote(part))
    want = "%d %d" % sysv_sum(data)
    got = " ".join(out.split()[:2])
    if st != 0 or got != want:
        sys.exit("auxsend: checksum mismatch on %s: A/UX sum says %r, expected %r" %
                 (part, out.strip(), want))
    run(t, "chmod %o %s" % (os.stat(a.file).st_mode & 0o777, quote(part)))
    out, st = run(t, "mv %s %s </dev/null" % (quote(part), quote(dest)))
    if st != 0:
        sys.exit("auxsend: mv failed: %s" % out.strip())
    secs = time.time() - start
    # wait for the logout so the next login finds the pty free
    t.send("exit\r\n")
    t.wait_closed(15)
    print("%s -> %s: %d bytes in %d s (%.1f KB/s), sum %s" %
          (a.file, dest, len(data), secs, len(data) / 1024.0 / max(secs, 0.001), want))


if __name__ == "__main__":
    main()
