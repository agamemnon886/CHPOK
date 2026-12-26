#!/bin/sh
# Modified by Kirill Brazhnikov, 2026-10-31: uses the x86_64-qemu build.
#
# Modified by Kirill Brazhnikov, 2026-12-26: the image is an argument, as make
# puts it into build/ in the top-level directory.
#
# Makes bootable.iso in the current directory: a CD with GRUB, which starts an
# image of the kernel. It needs grub-mkrescue.
#
# Usage: create_bootable.sh IMAGE    (build/x86_64-qemu/<project>/pok.elf)

if [ ! -f "$1" ]; then
	echo "Usage: $0 IMAGE" >&2
	exit 2
fi
image=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")

rm -rf iso
mkdir iso
cd iso
mkdir boot
mkdir boot/grub
cd boot/grub

echo "set timeout=15" > grub.cfg
echo "set default=0" >> grub.cfg
echo "menuentry \"RTLK\" {" >> grub.cfg
echo "multiboot /boot/kernel.bin" >> grub.cfg
echo "   boot" >> grub.cfg                
echo "}" >> grub.cfg

cd ../../
cp "$image" ./boot/kernel.bin
grub-mkrescue -o bootable.iso .

mv bootable.iso ../
cd ..
rm -rf iso
