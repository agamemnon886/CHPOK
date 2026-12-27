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
 * boards/x86-qemu/ldscripts/kernel.lds to x86_64 (64-bit).
 *
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/x86_64-qemu/ldscripts/kernel.lds (the board support packages are in
 * kernel/bsps).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the flags of the segment are
 * written out; the sections that aren't loaded are named, as the linker reports
 * every other one.
 *
 * Modified by Kirill Brazhnikov, 2026-12-25: a section .eh_frame, .got or .note
 * is an error of the linker; it was left out or put into the data; the sections
 * of COVERAGE=1 (__llvm_...).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * kernel/bsps/x86_64-qemu/ldscripts/kernel.lds; the comments name the files by
 * their new places.
 *
 * Modified by Kirill Brazhnikov, 2026-12-27: a comment names the file that
 * has the options of the linker now.
 */

OUTPUT_FORMAT("elf64-x86-64");
OUTPUT_ARCH("i386:x86-64")
ENTRY(_core_entry)

/*
 * QEMU's multiboot loader can't load ELF64 images, so it loads this file
 * as a flat image (see entry.S): everything is placed in a single segment,
 * which starts with the ELF headers at the beginning of the file. Thus
 * file offsets coincide with offsets from __pok_load_begin.
 */
PHDRS
{
	kernel PT_LOAD FILEHDR PHDRS FLAGS(7);
}

SECTIONS
{
	__pok_load_begin = 0x100000;
	. = __pok_load_begin + SIZEOF_HEADERS;

	__pok_begin = . ;

	.text :
	{
		*(.multiboot)
		*(.text .text.*)
	} :kernel

	.rodata :
	{
		*(.rodata .rodata.*)
	} :kernel

	/*
	 * Only with COVERAGE=1: the counters of the code and the bits of its
	 * decisions (jetos/kernel/coverage). Their descriptions aren't loaded
	 * (INFO).
	 */
	__llvm_prf_cnts : { *(__llvm_prf_cnts) } :kernel
	__llvm_prf_bits : { *(__llvm_prf_bits) } :kernel

	.data :
	{
		*(.data .data.*) *(.bss .bss.*) *(COMMON)

		__archive_begin = .;
		*(.archive)
		__archive_end = .;
		. = ALIGN(16);
		__archive2_begin = .;
		*(.archive2)
		__archive2_end = .;
	} :kernel

	/* End of the data loaded from the file. */
	__pok_load_end = . ;

	. = ALIGN(16);
	__pok_end = . ;

	/* Kernel heap starts at __pok_end, so nothing may be placed after it. */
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
