#!/bin/bash
#python build.py --stage 30 --native && python build_iso.py --stage 30 


FTP_FORWARD_1="hostfwd=tcp:127.0.0.1:8021-10.0.2.15:2121"
FTP_FORWARD_2="hostfwd=tcp:127.0.0.2:8021-10.0.3.15:2121"

for ((p=2122; p<=2153; p++)); do
    FTP_FORWARD_1+=",hostfwd=tcp:127.0.0.1:${p}-10.0.2.15:${p}"
    FTP_FORWARD_2+=",hostfwd=tcp:127.0.0.2:${p}-10.0.3.15:${p}"
done

/ucrt64/bin/qemu-system-i386 \
    -m 128 \
    \
    -cdrom dist/reactos-de-stage30.iso \
    -boot d \
    \
    -drive file=dbase-dos.img,format=raw,if=ide,index=1 \
    \
    -usb \
    -device usb-kbd,bus=usb-bus.0,port=1 \
    -device usb-mouse,bus=usb-bus.0,port=2 \
    \
    -audiodev sdl,id=audio0,in.voices=0,out.voices=1,out.frequency=48000,out.channels=2,out.format=s16 \
    -device AC97,audiodev=audio0 \
    \
    -netdev user,id=net0,net=10.0.2.0/24,${FTP_FORWARD_1} \
    -device rtl8139,netdev=net0,mac=52:54:00:12:34:56 \
    \
    -netdev user,id=net1,net=10.0.3.0/24,${FTP_FORWARD_2} \
    -device rtl8139,netdev=net1,mac=52:54:00:12:34:57 \
    \
    -debugcon file:userland52.log \
    -global isa-debugcon.iobase=0xe9
