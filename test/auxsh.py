#!/usr/bin/env python3
"""
auxsh.py - run shell commands on an A/UX machine over telnet.

  auxsh.py [--host H] [--port P] [--user U] [--password PW] 'command' ...

Logs in, runs each command with sh, prints its output and exits with the
status of the last command.  Meant for test VMs (QEMU user networking with a
hostfwd to the guest's telnet port).
"""
import argparse
import re
import socket
import sys
import time

IAC, DONT, DO, WONT, WILL, SB, SE = 255, 254, 253, 252, 251, 250, 240
ECHO, SGA = 1, 3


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

    def send(self, text):
        self.s.sendall(text.encode())


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--host", default="127.0.0.1")
    ap.add_argument("--port", type=int, default=2323)
    ap.add_argument("--user", default="root")
    ap.add_argument("--password", default="")
    ap.add_argument("--timeout", type=float, default=300)
    ap.add_argument("commands", nargs="+")
    a = ap.parse_args()

    t = Telnet(a.host, a.port, 5)
    t.read_until(rb"login: ?$", 60)
    t.send(a.user + "\r\n")
    got = t.read_until(rb"(Password: ?$|[#$%] ?$|TERM = .*$)", 60)
    if got.rstrip().endswith(b"Password:"):
        t.send(a.password + "\r\n")
        got = t.read_until(rb"([#$%] ?$|TERM = .*$)", 60)
    if b"TERM =" in got:
        t.send("vt100\r\n")
        t.read_until(rb"[#$%] ?$", 60)

    # a plain sh with a fixed prompt and no echo makes the output easy to cut
    t.send("exec /bin/sh\r\n")
    t.send("stty -echo; PS1='AUXSH> '; PS2=''; export PS1 PS2\r\n")
    t.read_until(rb"AUXSH> $", 60)
    status = 0
    for cmd in a.commands:
        t.send(cmd.replace("\n", "\r\n") + "\r\n" + "echo \"AUXSH-STATUS $?\"\r\n")
        out = t.read_until(rb"AUXSH-STATUS (\d+)\r?\n", a.timeout)
        m = re.search(rb"AUXSH-STATUS (\d+)\r?\n$", out)
        status = int(m.group(1))
        body = out[:m.start()].replace(b"AUXSH> ", b"").replace(b"\r\n", b"\n")
        sys.stdout.write(body.decode("latin-1"))
        sys.stdout.flush()
        t.read_until(rb"AUXSH> $", 60)
    t.send("exit\r\n")
    sys.exit(status)


if __name__ == "__main__":
    main()
