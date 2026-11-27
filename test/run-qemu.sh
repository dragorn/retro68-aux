#!/bin/sh
# Boot an A/UX 3.1 disk image on QEMU's Quadra 800 for testing.
#
#   test/run-qemu.sh WORKDIR
#
# WORKDIR holds aux.img (a copy of a bootable A/UX disk) and q800.rom.  Files
# put in WORKDIR/tftp can be fetched in A/UX with "tftp 10.0.2.2".  Host ports:
# 2323 -> telnet (test/auxsh.py), 2222 -> ssh, 8080 -> 8080 (http).  The
# monitor socket is WORKDIR/mon.sock (test/qmon.py).
set -e
dir=${1:?usage: run-qemu.sh WORKDIR}
cd "$dir"
mkdir -p tftp
exec qemu-system-m68k -M q800 -m 128 -bios q800.rom \
    -drive file=aux.img,format=raw,if=none,id=hd0 -device scsi-hd,scsi-id=0,drive=hd0 \
    -nic user,model=dp83932,mac=08:00:07:a2:a2:a2,tftp=tftp,hostfwd=tcp:127.0.0.1:2222-:22,hostfwd=tcp:127.0.0.1:2323-:23,hostfwd=tcp:127.0.0.1:8080-:8080 \
    -serial file:serial0.log -monitor unix:mon.sock,server,nowait -display none
