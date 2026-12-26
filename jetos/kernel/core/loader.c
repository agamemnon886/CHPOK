/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: loads 64-bit ELF images;
 * skips segments which are not PT_LOAD.
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; U suffixes for unsigned constants; discarded
 * results are cast to void; operands of the same essential type;
 * deviations are documented where a guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the ELF
 * headers are read through pointers to const; the printf() formats match
 * the size_t arguments; one declarator per declaration; operands of mixed
 * precedence are parenthesized; deviations are documented where a
 * guideline can't be followed.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-13: jet_space_layout_t is used by its
 * typedef name; the declarations of the partition images are moved to
 * kernel/include/core/loader.h.
 * Modified by Kirill Brazhnikov, 2026-11-14: the string literals of the Design
 * steps are wrapped at their spaces, each in one code span (they were cut
 * inside names).
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed.
 * Modified by Kirill Brazhnikov, 2026-12-13: the image is taken from the
 * archive as an element of the array __archive2_begin (it was an offset from
 * the address of a single char, which is undefined behaviour).
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators.
 * Modified by Kirill Brazhnikov, 2026-12-26: an image that begins in the area
 * that the kernel shares with the partition is a partition load error.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE). Long lines are wrapped at 80 columns.
 */

/**
 * @file
 * Contains all needed stuff to load partitions (elf files).
 * This needs the partitioning service (POK_NEEDS_PARTITIONS must
 * be defined) to work. (Written by Julian Pidancet and Julien Delange
 * for POK, 2008-2009.)
 */

#include <config.h>

#ifdef POK_NEEDS_PARTITIONS

#include <errno.h>
#include <types.h>
#include <libc.h>
#include <core/cpio.h>
#include <core/error.h>
#include <core/partition.h>
#include <core/debug.h>
#include <elf.h>
#include <uapi/kernel_shared_data.h>

#include <core/space.h>

#include <core/loader.h>

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): the partition ELF images are
 * byte arrays: their headers, segments and their copies in partition memory
 * are found by adding offsets and sizes to the start of the image and of the
 * memory, and the segments are checked against the bounds of that memory.
 */


/**
 * @funcname jet_loader_elf_load
 *
 * @description
 * Loads a partition's ELF image from the kernel's archive into the partition's
 * memory: checks the image and its PT_LOAD segments against the partition's
 * space, copies them and clears their BSS, and gives the entry point. A bad
 * image raises a configuration or partition load error. The area at the start
 * of the space, which the kernel shares with the partition, isn't for the
 * image: the kernel writes into it after the load.
 *
 * @params
 * @table
 * @row{elf_id, uint8_t, [in] The index of the image in the archive.}
 * @row{space_id, jet_space_id, [in] The partition's memory space.}
 * @row{entry, void (**)(void), [out] Where the entry point is stored.}
 * @endtable
 *
 * @globals
 * @table
 * @row{__archive2_begin, const char[], The start of the archive of images
 *   (linker)}
 * @row{pok_elf_sizes, size_t[], The size of each image (generated)}
 * @endtable
 *
 * @locals
 * @table
 * @row{elf_end_user, char *, The highest user address the segments reach}
 * @row{elf_header, const Elf_Ehdr *, The ELF header}
 * @row{elf_offset, size_t, The offset of the image in the archive}
 * @row{elf_phdr, const Elf_Phdr *, The program headers}
 * @row{elf_section_end_user, char *, The user address of the end of a segment}
 * @row{elf_size, size_t, The size of the image}
 * @row{elf_span, ptrdiff_t, How far the segments reach above the space's start}
 * @row{elf_start, const char *, The start of the image}
 * @row{filesz, size_t, The size of a segment in the file}
 * @row{i, uint32_t, The index of an image, then of a program header}
 * @row{kernel_dest, char *, The kernel address of a segment}
 * @row{memsz, size_t, The size of a segment in memory}
 * @row{space_layout, jet_space_layout_t, The space's user and kernel addresses
 *   and its size}
 * @row{user_dest, char *, The user address of a segment}
 * @row{user_start, char *, The first user address for the image}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LOADER_JET_LOADER_ELF_LOAD_01}: @p jet_loader_elf_load() shall
 *   take the ELF image of a partition from the archive of the kernel.
 *   @traced_from{SRQ_JET_PART_002, SRQ_JET_GEN_004}
 *   @traces_to{LLRQ_LOADER_JET_LOADER_ELF_LOAD_01}
 * - @hlrid{HLRQ_LOADER_JET_LOADER_ELF_LOAD_02}: @p jet_loader_elf_load() shall
 *   copy each loadable segment of the image to its address in the memory space
 *   of the partition and clear the rest of the segment's memory.
 *   @traced_from{SRQ_JET_PART_002}
 *   @traces_to{LLRQ_LOADER_JET_LOADER_ELF_LOAD_08,
 *     LLRQ_LOADER_JET_LOADER_ELF_LOAD_09}
 * - @hlrid{HLRQ_LOADER_JET_LOADER_ELF_LOAD_03}: @p jet_loader_elf_load() shall
 *   give the entry point of the image.
 *   @traced_from{SRQ_JET_PART_002}
 *   @traces_to{LLRQ_LOADER_JET_LOADER_ELF_LOAD_04}
 * - @hlrid{HLRQ_LOADER_JET_LOADER_ELF_LOAD_04}: If the image is not an ELF
 *   image, has a loadable segment whose file size exceeds its memory size or
 *   has loadable segments outside the memory space of the partition,
 *   @p jet_loader_elf_load() shall raise the error
 *   @p{POK_ERROR_ID_PARTLOAD_ERROR} before it copies any segment.
 *   @traced_from{SRQ_JET_PART_003, SRQ_JET_PART_012}
 *   @traces_to{LLRQ_LOADER_JET_LOADER_ELF_LOAD_03,
 *     LLRQ_LOADER_JET_LOADER_ELF_LOAD_05, LLRQ_LOADER_JET_LOADER_ELF_LOAD_06,
 *     LLRQ_LOADER_JET_LOADER_ELF_LOAD_07}
 * - @hlrid{HLRQ_LOADER_JET_LOADER_ELF_LOAD_05}: If the image is larger than the
 *   memory space of the partition, @p jet_loader_elf_load() shall raise the
 *   error @p{POK_ERROR_ID_CONFIG_ERROR}.
 *   @traced_from{SRQ_JET_CFG_003}
 *   @traces_to{LLRQ_LOADER_JET_LOADER_ELF_LOAD_02}
 * - @hlrid{HLRQ_LOADER_JET_LOADER_ELF_LOAD_06}: If the image has a loadable
 *   segment that begins in the area of 8192 bytes at the start of the memory
 *   space of the partition that the kernel shares with it,
 *   @p jet_loader_elf_load() shall raise the error
 *   @p{POK_ERROR_ID_PARTLOAD_ERROR} before it copies any segment.
 *   @traced_from{SRQ_JET_PART_003, SRQ_JET_PART_012, SRQ_JET_MEM_009}
 *   @traces_to{LLRQ_LOADER_JET_LOADER_ELF_LOAD_06}
 *
 * @llr
 * - @llrid{LLRQ_LOADER_JET_LOADER_ELF_LOAD_01}: @p jet_loader_elf_load() shall
 *   call @p ja_space_layout_get() once with @p space_id, and take as the image
 *   the @p{pok_elf_sizes[elf_id]} bytes that start at @p{__archive2_begin} plus
 *   the sum of the first @p elf_id elements of @p pok_elf_sizes.
 *   @traced_from{HLRQ_LOADER_JET_LOADER_ELF_LOAD_01}
 * - @llrid{LLRQ_LOADER_JET_LOADER_ELF_LOAD_02}: If @p{pok_elf_sizes[elf_id]} is
 *   greater than the size of the layout, @p jet_loader_elf_load() shall call
 *   @p printf() with
 *   @p{"Attempt to load elf %%u of size %%zx into space of size %%zx.\n"},
 *   @p elf_id, that size and the size of the layout, and then
 *   @p pok_raise_error() with @p{POK_ERROR_ID_CONFIG_ERROR}, @p{FALSE} and
 *   NULL.
 *   @traced_from{HLRQ_LOADER_JET_LOADER_ELF_LOAD_05}
 * - @llrid{LLRQ_LOADER_JET_LOADER_ELF_LOAD_03}: If the first four bytes of
 *   @p e_ident of the ELF header of the image are not @p{0x7f}, @p{0x45},
 *   @p{0x4c} and @p{0x46}, @p jet_loader_elf_load() shall call @p printf() with
 *   @p{"Partition's ELF has incorrect format"} and then @p pok_raise_error()
 *   with @p{POK_ERROR_ID_PARTLOAD_ERROR}, @p{FALSE} and NULL.
 *   @traced_from{HLRQ_LOADER_JET_LOADER_ELF_LOAD_04}
 * - @llrid{LLRQ_LOADER_JET_LOADER_ELF_LOAD_04}: @p jet_loader_elf_load() shall
 *   store @p e_entry of the ELF header at @p entry.
 *   @traced_from{HLRQ_LOADER_JET_LOADER_ELF_LOAD_03}
 * - @llrid{LLRQ_LOADER_JET_LOADER_ELF_LOAD_05}: For each of the @p e_phnum
 *   program headers (at @p e_phoff in the image) whose @p p_type is @p{PT_LOAD}
 *   and whose @p p_filesz is greater than its @p p_memsz,
 *   @p jet_loader_elf_load() shall call @p printf() with @p{"Partition's ELF
 *   has section with 'filesz=%%zu' which is more than 'memsz=%%zu'.\n"},
 *   @p p_filesz and @p p_memsz, and then @p pok_raise_error() with
 *   @p{POK_ERROR_ID_PARTLOAD_ERROR}, @p{FALSE} and NULL.
 *   @traced_from{HLRQ_LOADER_JET_LOADER_ELF_LOAD_04}
 * - @llrid{LLRQ_LOADER_JET_LOADER_ELF_LOAD_06}: For each program header whose
 *   @p p_type is @p{PT_LOAD} and whose @p p_vaddr is less than the user address
 *   of the layout plus @p{JET_KERNEL_SHARED_SIZE}, @p jet_loader_elf_load()
 *   shall call @p printf() with @p{"Partition's ELF maps to virtual address
 *   %%p, but space starts with %%p.\n"}, @p p_vaddr and this sum, and then
 *   @p pok_raise_error() with @p{POK_ERROR_ID_PARTLOAD_ERROR}, @p{FALSE} and
 *   NULL.
 *   @traced_from{HLRQ_LOADER_JET_LOADER_ELF_LOAD_04,
 *     HLRQ_LOADER_JET_LOADER_ELF_LOAD_06}
 * - @llrid{LLRQ_LOADER_JET_LOADER_ELF_LOAD_07}: If the highest end (@p p_vaddr
 *   plus @p p_memsz) of the @p{PT_LOAD} segments is greater than the user
 *   address of the layout plus its size, @p jet_loader_elf_load() shall call
 *   @p printf() with @p{"ERROR: Elf maps up to virtual address %%p, which is
 *   above section's start by 0x%%zx. But size of the section is only
 *   0x%%zx.\n"}, that end, the end minus the user address and the size of the
 *   layout, then @p printf() with @p{"HINT: Probably, you need to configure
 *   more space for the partition.\n"}, and then @p pok_raise_error() with
 *   @p{POK_ERROR_ID_PARTLOAD_ERROR}, @p{FALSE} and NULL.
 *   @traced_from{HLRQ_LOADER_JET_LOADER_ELF_LOAD_04}
 * - @llrid{LLRQ_LOADER_JET_LOADER_ELF_LOAD_08}: After these checks,
 *   @p jet_loader_elf_load() shall, for each program header whose @p p_type is
 *   @p{PT_LOAD}, copy with @p memcpy() its @p p_filesz bytes at @p p_offset in
 *   the image to the kernel address of its @p p_vaddr (the kernel address of
 *   the layout plus @p p_vaddr minus its user address), and set the @p p_memsz
 *   minus @p p_filesz bytes after them to 0 with @p memset().
 *   @traced_from{HLRQ_LOADER_JET_LOADER_ELF_LOAD_02}
 * - @llrid{LLRQ_LOADER_JET_LOADER_ELF_LOAD_09}: @p jet_loader_elf_load() shall
 *   neither check nor copy a program header whose @p p_type is not @p{PT_LOAD}.
 *   @traced_from{HLRQ_LOADER_JET_LOADER_ELF_LOAD_02}
 *
 * @design
 * 1. Call @p ja_space_layout_get() with the arguments @p space_id and the
 *    address of @p space_layout. @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_01}
 * 2. Set @p elf_offset to @p 0. @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_01}
 * 3. Set @p i to @p 0; then while @p i is less than @p elf_id, repeat (after
 *    each pass: increment @p i): @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_01}
 *    1. Add @p{pok_elf_sizes[i]} to @p elf_offset.
 * 4. Set @p elf_size to @p{pok_elf_sizes[elf_id]}.
 *    @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_01}
 * 5. If @p elf_size is greater than @p{space_layout.size}:
 *    @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_02}
 *    1. Call @p printf() with the arguments
 *       @p{"Attempt to load elf %%u of size %%zx into space of size %%zx.\n"},
 *       @p elf_id, @p elf_size and @p space_layout.size.
 *    2. Call @p pok_raise_error() with the arguments
 *       @p{POK_ERROR_ID_CONFIG_ERROR}, @p{FALSE} and @p NULL.
 * 6. Set @p elf_start to @p{&__archive2_begin[elf_offset]}.
 *    @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_01}
 * 7. Set @p elf_header to @p{(const Elf_Ehdr*)elf_start}.
 *    @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_03}
 * 8. If @p{elf_header->e_ident[0]} is not equal to @p{0x7fU} or
 *    @p{elf_header->e_ident[1]} is not equal to @p{0x45U} or
 *    @p{elf_header->e_ident[2]} is not equal to @p{0x4cU} or
 *    @p{elf_header->e_ident[3]} is not equal to @p{0x46U}:
 *    @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_03}
 *    1. Call @p printf() with the argument
 *       @p{"Partition's ELF has incorrect format"}.
 *    2. Call @p pok_raise_error() with the arguments
 *       @p{POK_ERROR_ID_PARTLOAD_ERROR}, @p{FALSE} and @p NULL.
 * 9. Set @p{*entry} to @p{(void (*)(void)) elf_header->e_entry}.
 *    @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_04}
 * 10. Set @p elf_phdr to
 *     @p{(const Elf_Phdr*)(elf_start + elf_header->e_phoff)}.
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_05},
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_06},
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_07},
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_08}
 * 11. Set @p elf_end_user to @p space_layout.user_addr.
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_07}
 * 12. Set @p user_start to @p{space_layout.user_addr + JET_KERNEL_SHARED_SIZE}.
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_06}
 * 13. Set @p i to @p{0U}; then while @p i is less than @p{elf_header->e_phnum},
 *     repeat (after each pass: increment @p i):
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_05},
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_06},
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_07},
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_09}
 *     1. If @p{elf_phdr[i].p_type} is not equal to @p{PT_LOAD}:
 *        @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_09}
 *        1. Go on with the next pass of the loop.
 *     2. Set @p user_dest to @p{(char *)elf_phdr[i].p_vaddr}.
 *     3. Set @p filesz to @p{elf_phdr[i].p_filesz}.
 *     4. Set @p memsz to @p{elf_phdr[i].p_memsz}.
 *     5. If @p filesz is greater than @p{memsz}:
 *        @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_05}
 *        1. Call @p printf() with the arguments
 *           @p{"Partition's ELF has section with 'filesz=%%zu' which is more "}
 *           @p{"than 'memsz=%%zu'.\n"}, @p filesz and @p memsz.
 *        2. Call @p pok_raise_error() with the arguments
 *           @p{POK_ERROR_ID_PARTLOAD_ERROR}, @p{FALSE} and @p NULL.
 *     6. If @p user_dest is less than @p{user_start}:
 *        @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_06}
 *        1. Call @p printf() with the arguments @p{"Partition's ELF maps to
 *           virtual address %%p, but space starts "} @p{"with %%p.\n"},
 *           @p user_dest and @p user_start.
 *        2. Call @p pok_raise_error() with the arguments
 *           @p{POK_ERROR_ID_PARTLOAD_ERROR}, @p{FALSE} and @p NULL.
 *     7. Set @p elf_section_end_user to @p{user_dest + memsz}.
 *        @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_07}
 *     8. If @p elf_end_user is less than @p{elf_section_end_user}:
 *        @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_07}
 *        1. Set @p elf_end_user to @p elf_section_end_user.
 * 14. If @p elf_end_user is greater than
 *     @p{(space_layout.user_addr + space_layout.size)}:
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_07}
 *     1. Set @p elf_span to @p{elf_end_user - space_layout.user_addr}.
 *     2. Call @p printf() with the arguments @p{"ERROR: Elf maps up to virtual
 *        address %%p, which is above section's " "start by 0x%%zx. But size of
 *        the section is only 0x%%zx.\n"}, @p elf_end_user,
 *        @p{(size_t) elf_span} and @p space_layout.size.
 *     3. Call @p printf() with the argument
 *        @p{"HINT: Probably, you need to configure more space for the "}
 *        @p{"partition.\n"}.
 *     4. Call @p pok_raise_error() with the arguments
 *        @p{POK_ERROR_ID_PARTLOAD_ERROR}, @p{FALSE} and @p NULL.
 * 15. Set @p i to @p{0U}; then while @p i is less than @p{elf_header->e_phnum},
 *     repeat (after each pass: increment @p i):
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_08},
 *     @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_09}
 *     1. If @p{elf_phdr[i].p_type} is not equal to @p{PT_LOAD}:
 *        @llrref{LLRQ_LOADER_JET_LOADER_ELF_LOAD_09}
 *        1. Go on with the next pass of the loop.
 *     2. Set @p user_dest to @p{(char *)elf_phdr[i].p_vaddr}.
 *     3. Set @p filesz to @p{elf_phdr[i].p_filesz}.
 *     4. Set @p memsz to @p{elf_phdr[i].p_memsz}.
 *     5. Set @p kernel_dest to
 *        @p{space_layout.kernel_addr + (user_dest - space_layout.user_addr)}.
 *     6. Call @p memcpy() with the arguments @p kernel_dest,
 *        @p{elf_phdr[i].p_offset + elf_start} and @p filesz.
 *     7. Call @p memset() with the arguments @p{kernel_dest + filesz}, @p 0 and
 *        @p{memsz - filesz}.
 *
 * @calls
 * - ja_space_layout_get()
 * - printf()
 * - pok_raise_error()
 * - memcpy()
 * - memset()
 */
void jet_loader_elf_load   (uint8_t elf_id,
                                 jet_space_id space_id,
                                 void (** entry)(void))
{
    size_t elf_offset;
    size_t elf_size;

    jet_space_layout_t space_layout;
    ja_space_layout_get(space_id, &space_layout);

    elf_offset = 0;
    for (uint8_t i = 0; i < elf_id; i++) {
        elf_offset += pok_elf_sizes[i];
    }

    elf_size = pok_elf_sizes[elf_id];

    if (elf_size > space_layout.size)
    {
         (void) printf(
             "Attempt to load elf %u of size %zx into space of size %zx.\n",
            elf_id, elf_size, space_layout.size);
         pok_raise_error(POK_ERROR_ID_CONFIG_ERROR, FALSE, NULL);
    }

    const char* elf_start = &__archive2_begin[elf_offset];

    const Elf_Ehdr*  elf_header;
    const Elf_Phdr*  elf_phdr;

    /*
     * MISRA C:2025 Rule 11.3 deviation: the partition's ELF image is an array
     * of bytes in the kernel image; its headers are read through the ELF
     * structure types. The archive aligns each image for that.
     */
    elf_header = (const Elf_Ehdr*)elf_start;

    if ((elf_header->e_ident[0] != 0x7fU) ||
         (elf_header->e_ident[1] != 0x45U) || /* 'E' */
         (elf_header->e_ident[2] != 0x4cU) || /* 'L' */
         (elf_header->e_ident[3] != 0x46U))       /* 'F' */
    {
        (void) printf("Partition's ELF has incorrect format");
        pok_raise_error(POK_ERROR_ID_PARTLOAD_ERROR, FALSE, NULL);
    }

    /* MISRA C:2025 Rule 11.1 deviation: the ELF entry point is an address. */
    *entry = (void (*)(void)) elf_header->e_entry;

    elf_phdr = (const Elf_Phdr*)(elf_start + elf_header->e_phoff);

    // First cycle: determine the last virtual address in the elf
    char* elf_end_user = space_layout.user_addr;

    // The area shared with the partition comes first, then the image.
    char* user_start = space_layout.user_addr + JET_KERNEL_SHARED_SIZE;

    for (uint32_t i = 0U; i < elf_header->e_phnum; ++i)
    {
        // Only PT_LOAD segments occupy memory (e.g. PT_GNU_STACK has p_vaddr 0).
        if (elf_phdr[i].p_type != PT_LOAD) {
            continue;
        }

        /* MISRA C:2025 Rule 11.4 deviation: p_vaddr is a user-space address. */
        char* user_dest = (char *)elf_phdr[i].p_vaddr;
        size_t filesz = elf_phdr[i].p_filesz;
        size_t memsz = elf_phdr[i].p_memsz;

        if(filesz > memsz)
        {
           (void) printf(
               "Partition's ELF has section with 'filesz=%zu' which is more "
               "than 'memsz=%zu'.\n",
               filesz, memsz);
           pok_raise_error(POK_ERROR_ID_PARTLOAD_ERROR, FALSE, NULL);
        }


        if(user_dest < user_start)
        {
           (void) printf(
               "Partition's ELF maps to virtual address %p, but space starts "
               "with %p.\n",
               user_dest, user_start);
           pok_raise_error(POK_ERROR_ID_PARTLOAD_ERROR, FALSE, NULL);
        }

          // Where given section ends(in user space).
        char* elf_section_end_user = user_dest + memsz;

        if(elf_end_user < elf_section_end_user) {
           elf_end_user = elf_section_end_user;
        }
    }

    if(elf_end_user > (space_layout.user_addr + space_layout.size))
    {
       ptrdiff_t elf_span = elf_end_user - space_layout.user_addr;

       (void) printf(
           "ERROR: Elf maps up to virtual address %p, which is above section's "
           "start by 0x%zx. But size of the section is only 0x%zx.\n",
         elf_end_user, (size_t) elf_span, space_layout.size);
       (void) printf(
           "HINT: Probably, you need to configure more space for the "
           "partition.\n");
       pok_raise_error(POK_ERROR_ID_PARTLOAD_ERROR, FALSE, NULL);
    }

    for (uint32_t i = 0U; i < elf_header->e_phnum; ++i)
    {
        // Only PT_LOAD segments occupy memory (e.g. PT_GNU_STACK has p_vaddr 0).
        if (elf_phdr[i].p_type != PT_LOAD) {
            continue;
        }

        /* MISRA C:2025 Rule 11.4 deviation: p_vaddr is a user-space address. */
        char* user_dest = (char *)elf_phdr[i].p_vaddr;
        size_t filesz = elf_phdr[i].p_filesz;
        size_t memsz = elf_phdr[i].p_memsz;

        assert((user_dest >= space_layout.user_addr)
               && ((user_dest + filesz)
                   <= (space_layout.user_addr + space_layout.size))
               && ((user_dest + memsz)
                   <= (space_layout.user_addr + space_layout.size)));

        char* kernel_dest = space_layout.kernel_addr + (user_dest - space_layout.user_addr);

        (void) memcpy (kernel_dest, elf_phdr[i].p_offset + elf_start, filesz);
        (void) memset (kernel_dest + filesz, 0, memsz - filesz);
   }
}

#endif /* POK_NEEDS_PARTITIONS */
