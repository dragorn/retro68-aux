#!/usr/bin/env python3
"""
qmon.py - drive a QEMU instance through its monitor socket.

  qmon.py SOCK shot FILE.png        screenshot
  qmon.py SOCK type 'text\\n'        type text (\\n = Return)
  qmon.py SOCK key ctrl-c           one sendkey combination
  qmon.py SOCK cmd 'info status'    any monitor command
"""
import socket
import sys
import time

KEYS = {
    " ": "spc", "\n": "ret", "\t": "tab", "-": "minus", "=": "equal", "[": "bracket_left",
    "]": "bracket_right", ";": "semicolon", "'": "apostrophe", "`": "grave_accent",
    "\\": "backslash", ",": "comma", ".": "dot", "/": "slash",
}
SHIFTED = {
    "!": "1", "@": "2", "#": "3", "$": "4", "%": "5", "^": "6", "&": "7", "*": "8", "(": "9",
    ")": "0", "_": "minus", "+": "equal", "{": "bracket_left", "}": "bracket_right",
    ":": "semicolon", '"': "apostrophe", "~": "grave_accent", "|": "backslash", "<": "comma",
    ">": "dot", "?": "slash",
}


def monitor(path, commands):
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.connect(path)
    s.settimeout(2)
    out = b""

    def drain():
        nonlocal out
        try:
            while True:
                d = s.recv(65536)
                if not d:
                    break
                out += d
                if out.endswith(b"(qemu) "):
                    break
        except socket.timeout:
            pass

    drain()
    for c in commands:
        out = b""
        s.sendall(c.encode() + b"\n")
        drain()
        yield out.decode(errors="replace")
    s.close()


def keyname(ch):
    if ch.isalpha():
        return ("shift-" + ch.lower()) if ch.isupper() else ch
    if ch.isdigit():
        return ch
    if ch in KEYS:
        return KEYS[ch]
    if ch in SHIFTED:
        return "shift-" + SHIFTED[ch]
    raise SystemExit(f"no key for {ch!r}")


def main():
    sock, op, arg = sys.argv[1], sys.argv[2], sys.argv[3]
    if op == "shot":
        list(monitor(sock, [f"screendump {arg} -f png"]))
    elif op == "type":
        text = arg.encode().decode("unicode_escape")
        for _ in monitor(sock, [f"sendkey {keyname(c)} 60" for c in text]):
            time.sleep(0.03)
    elif op == "key":
        list(monitor(sock, [f"sendkey {arg}"]))
    elif op == "cmd":
        for r in monitor(sock, [arg]):
            print(r)


if __name__ == "__main__":
    main()
