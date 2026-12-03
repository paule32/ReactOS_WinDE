#!/bin/bash
#python build.py --stage 30 --native && python build_iso.py --stage 30 
/ucrt64/bin/qemu-system-i386 \
    -m 128 \
    \
    -cdrom dist/reactos-de-stage30.iso \
    -boot d \
    \
    -drive file=dbase-dos.img,format=raw,if=ide,index=1 \
    \
    -debugcon file:userland52.log \
    -global isa-debugcon.iobase=0xe9 \
    \
    -netdev user,id=net0,net=10.0.2.0/24 \
    -device rtl8139,netdev=net0,mac=52:54:00:12:34:56 \
    \
    -netdev user,id=net1,net=10.0.3.0/24 \
    -device rtl8139,netdev=net1,mac=52:54:00:12:34:57
