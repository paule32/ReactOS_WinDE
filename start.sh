#!/bin/bash

# in Megabyte
export REDE_DISKCACHE_MIB=16

#python tools/build_gmp32.py --pack-pe
#python build.py     --stage 30  \
#    --native                    \
#    --pack-pe --gmp
#python build_iso.py --stage 30  \
#    --pack-pe                   \
#    --pack-kernel=lzma          \
#    --pack-native=lzma          \
#    --rebuild --rdp 16

FTP_FORWARD="hostfwd=tcp:127.0.0.1:8021-10.0.2.15:2121"
RDP_FORWARD="hostfwd=tcp:127.0.0.1:13389-10.0.2.15:3389"

for ((p=2122; p<=2153; p++)); do
    FTP_FORWARD_1+=",hostfwd=tcp:127.0.0.1:${p}-10.0.2.15:${p}"
done

#-device VGA,vgamem_mb=64 \
/ucrt64/bin/qemu-system-x86_64.exe \
    -m   512  \
    -cpu max  \
    -vga none \
    -device VGA,vgamem_mb=128 \
    \
    -cdrom dist/reactos-de-stage30.iso \
    -boot d \
    \
    -drive file=dbase-dos-repariert-fix.img,format=raw,if=ide,index=1 \
    \
    -usb \
    -device usb-kbd,bus=usb-bus.0,port=1 \
    -device usb-mouse,bus=usb-bus.0,port=2 \
    \
    -audiodev sdl,id=audio0,in.voices=0,out.voices=1,out.frequency=48000,out.channels=2,out.format=s16 \
    -device AC97,audiodev=audio0 \
    \
    -netdev user,id=net0,net=10.0.2.0/24,${FTP_FORWARD},${RDP_FORWARD} \
    -device rtl8139,netdev=net0,mac=52:54:00:12:34:56 \
    \
    -netdev tap,id=net1,ifname="QEMU-TAP" \
    -device rtl8139,netdev=net1,mac=52:54:00:12:34:57

#    \
#    -debugcon file:userland52.log \
#    -global isa-debugcon.iobase=0xe9

#python build.py --stage 30 --native --pack-pe --pack-kernel=lzma --pack-native=lzma && \
#python build_iso.py --stage 30
    
#python -3.14 tools\printserver209.py --queue "office=OneNote" --archive "./tmp/svr"

### PowerShell:
#curl.exe --disable-epsv --max-time 120 --user "paule32" `
#   --upload-file "JUMPSTRT.DOC" `
#   --write-out "`nFTP %{response_code}, Upload %{size_upload} Byte, %{time_total} s, %{speed_upload} Byte/s`n" `
#   "ftp://192.168.10.34:2121/TEST/CURLTEST.DOC"
###
