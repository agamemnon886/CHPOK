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
 * written out, as ld.lld makes a segment for each kind of section otherwise;
 * the sections that aren't loaded are named, as the linker reports every other
 * one.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: a section .eh_frame, .got or .note
 * is an error of the linker; it was left out or put into the data; the sections
 * of COVERAGE=1 (__llvm_...).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/bsps/x86_64-qemu/ldscripts/partition.lds; the comments name the files
 * by their new places. The area that the kernel shares with the partition has
 * 0x2000 bytes instead of 0x1000.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: a comment names the file that
 * has the options of the linker now.
 */

OUTPUT_FORMAT("elf64-x86-64");
OUTPUT_ARCH("i386:x86-64")
ENTRY(pok_partition_start)

/*
 * One segment for the whole partition: the kernel maps the memory of the
 * partition itself, writable and executable, whatever the flags of the
 * segment say. It starts at __partition_begin: the ELF headers aren't
 * loaded (the area before it is shared with the kernel).
 */
PHDRS
{
	partition PT_LOAD FLAGS(7);
}

SECTIONS
{
	/* This should coincide with ja_space_shared_data() and POK_PARTITION_MEMORY_BASE in the kernel. */
	kshd = 0x40000000;

	/*
	 * The area that the kernel shares with the partition has
	 * JET_KERNEL_SHARED_SIZE bytes (uapi/kernel_shared_data.h). The kernel
	 * refuses to load a partition whose code begins in it.
	 */
	. = kshd + 0x2000;

	__partition_begin = . ;

	.text :
	{
		*(.text .text.*)
	} :partition

	.rodata :
	{
		*(.rodata .rodata.*)
	} :partition

	/*
	 * Only with COVERAGE=1: the counters of the code and the bits of its
	 * decisions (jetos/kernel/coverage). Their descriptions aren't loaded
	 * (INFO).
	 */
	__llvm_prf_cnts : { *(__llvm_prf_cnts) } :partition
	__llvm_prf_bits : { *(__llvm_prf_bits) } :partition

	.data :
	{
		*(.data .data.*) *(.bss .bss.*) *(COMMON)
	} :partition

	__partition_end = . ;

	/DISCARD/ : { *(.comment) }

	/*
	 * The sections that aren't loaded: the debug information and the symbols.
	 * The linker reports every section that this script doesn't name
	 * (--orphan-handling=error in the top-level Makefile): the compiler
	 * makes none for exceptions (.eh_frame), addresses of objects (.got) or
	 * notes.
	 */
	.debug_abbrev 0 : { *(.debug_abbrev) }
	.debug_addr 0 : { *(.debug_addr) }
	.debug_aranges 0 : { *(.debug_aranges) }
	.debug_frame 0 : { *(.debug_frame) }
	.debug_info 0 : { *(.debug_info) }
	.debug_line 0 : { *(.debug_line) }
	.debug_line_str 0 : { *(.debug_line_str) }
	.debug_loclists 0 : { *(.debug_loclists) }
	.debug_rnglists 0 : { *(.debug_rnglists) }
	.debug_str 0 : { *(.debug_str) }
	.debug_str_offsets 0 : { *(.debug_str_offsets) }
	__llvm_prf_data 0 (INFO) : { *(__llvm_prf_data) }
	__llvm_prf_names 0 (INFO) : { *(__llvm_prf_names) }
	__llvm_covmap 0 : { *(__llvm_covmap) }
	__llvm_covfun 0 : { *(__llvm_covfun) }
	.symtab 0 : { *(.symtab) }
	.strtab 0 : { *(.strtab) }
	.shstrtab 0 : { *(.shstrtab) }
}
