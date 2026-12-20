# kh9

kh9 is an experimental x86-64 operating system written in C, C++ and Assembly. It boots through GRUB 2 using Multiboot2.

Current components:
- GDT, IDT, interrupt handling and PIC
- Physical memory allocator and kernel heap
- VGA text output, PS/2 keyboard, PIT and PC speaker
- ATA PIO and an experimental FAT16 reader
- Kernel shell and a basic VFS
- Early process switching and a ring-3 demo
- Experimental four-level virtual memory manager

## Build

Requires GNU Make, GCC, G++, NASM, GNU Binutils, GRUB 2 with Multiboot2 support, Xorriso and QEMU.

```sh
make iso
make run
make clean
```

`make run` starts QEMU with `disk.img`, 2 vCPUs and 2 GiB of memory.

kh9 is experimental. Use QEMU; hardware support and user-space functionality are limited.

Licensed under GPL-3.0.
