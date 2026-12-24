/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * boards/x86-qemu/ldscripts/partition.lds to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the partition
 * entry point is pok_partition_start (__pok_partition_start was a
 * reserved identifier).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/x86_64-qemu/ldscripts/partition.lds (the board support packages are
 * in kernel/bsps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the segment and its flags are
 * written out, as ld.lld makes a segment for each kind of section otherwise.
 */

OUTPUT_FORMAT("elf64-x86-64");
OUTPUT_ARCH("i386:x86-64")
ENTRY(pok_partition_start)

/*
 * One segment for the whole partition: the kernel maps the memory of the
 * partition itself, writable and executable, whatever the flags of the
 * segment say. It starts at __partition_begin: the ELF headers aren't
 * loaded (the page before it is the data shared with the kernel).
 */
PHDRS
{
	partition PT_LOAD FLAGS(7);
}

SECTIONS
{
	/* This should coincide with ja_space_shared_data() and POK_PARTITION_MEMORY_BASE in the kernel. */
	kshd = 0x40000000;

	. = 0x40001000;

	__partition_begin = . ;

	.text :
	{
		*(.text .text.*)
	} :partition

	.rodata :
	{
		*(.rodata .rodata.*)
	} :partition

	.data :
	{
		*(.data .data.*) *(.got .got.*) *(.bss .bss.*) *(COMMON)
	} :partition

	__partition_end = . ;

	/DISCARD/ : { *(.comment) *(.note .note.*) *(.eh_frame*) }
}
