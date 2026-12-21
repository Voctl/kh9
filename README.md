kh9 

![fetch](docs/fetch.png)

kh9 is an experimental x86-64 operating system written in c,
c++ and assembly. it boots through grub 2 using multiboot2.

the kernel includes interrupt handling, physical memory
management, a kernel heap, vga text output, ps/2 keyboard
support, ata pio, a basic vfs and shell, process switching
and an experimental virtual memory manager.

if u want to building and running kh9
you will need gnu make, gcc, g++, nasm, gnu binutils,
grub 2, xorriso and qemu.

run "make iso" to build the image, or "make run" to
build and start kh9 in qemu.

kh9 is experimental. hardware support and user-space
functionality are limited.

kh9 is licensed under the gpl-3.0.
