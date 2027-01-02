/*
	Copyright (C) 2026-2027 Kirill Brazhnikov <agamemnon886@gmail.com>

	Redistribution and use in source and binary forms, with or without
	modification, are permitted provided that the following conditions
	are met:

	1. Redistributions of source code must retain the above copyright
	   notice, this list of conditions and the following disclaimer.

	2. Redistributions in binary form must reproduce the above copyright
	   notice, this list of conditions and the following disclaimer in the
	   documentation and/or other materials provided with the distribution.

	THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
	"AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
	LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
	A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
	HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
	SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
	LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
	DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
	THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
	(INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
	OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

	Modified by Kirill Brazhnikov, 2026-12-26: a comment names a file of the
	build with make instead of one of the build with SCons; moved from
	tests/coverage/coverage.c; the comments name the files by their new
	places.

	Modified by Kirill Brazhnikov, 2026-12-27: the comments name the files
	that have the options and the rules of the build now. The output of the
	partitions is that of jet_console_write_partition(), and the counters go
	past the output buffer of the console.

	Modified by Kirill Brazhnikov, 2027-01-02: a long text of a partition is
	searched for "DONE:" in parts, which delays no slot.
*/

/*
	WHAT THIS FILE DOES

	With COVERAGE=1, the compiler adds counters to the code of the kernel
	and of the libraries (COUNTERS in the top-level Makefile): at the start
	of each piece of the code, an instruction raises a counter in the
	memory. For each decision with several conditions there are also bits,
	which note how the conditions came out (MC/DC). The code only counts:
	something has to bring the counters out of the system at the end. That
	is this file. It prints them as text on the console, and
	misc/scripts/coverage makes the report from that text.

	LLVM has a library for this, which writes the counters into a file when
	a program ends. It isn't used: there are no files here, and the system
	never ends.

	Why the console: every board has one. So the coverage is measured in the
	same way on a board, in QEMU or in a VM, without a debugger.

	HOW IT GETS CONTROL

	The kernel, the BSPs and the partitions know nothing of this file. The
	linker connects it (--wrap=<function>, JETOS_LDFLAGS in the top-level
	Makefile): each call of jet_on_tick() in the kernel, for example, goes
	to __wrap_jet_on_tick() below, which does its part and then calls
	__real_jet_on_tick(), the function of the kernel. So no source of the
	kernel is changed for the measurement, and its object files are the same
	as without this file.

	Only five functions are wrapped. They are the moments at which something
	has to be done, in this order:

	1. pok_sched_start(), the end of the kernel's start: finds the counters
	   of the kernel and of each partition, and takes memory for their sums.
	2. jet_loader_elf_load(), the load of a partition: a partition that
	   starts again is loaded again, and that overwrites its counters. They
	   are added to the sums before. Nothing is printed: it would take time
	   in the middle of the test.
	3. jet_console_write_partition(), all output of the partitions: looks
	   for "DONE:", the last line of each partition of a test
	   (tests/README). When all partitions have printed it, the test is
	   over.
	4. jet_on_tick(), the timer interrupt: half a second later, prints the
	   counters. Then the system goes on, as it does without this file.
	5. pok_fatal(), a fatal error: prints the counters before the kernel
	   stops, since nothing runs after that.

	WHY THE OUTPUT DOESN'T COUNT ITSELF

	The report has to show what the tests have run, not what this file runs:

	- this file is compiled without counters (coverage.o in
	  misc/make/RULES.project);
	- it calls only functions of the kernel that run in every test anyway. A
	  call of strcmp(), for example, would mark strcmp() as tested, although
	  no test calls it: is_same() below does its work;
	- the printing runs code of the kernel that has counters, such as the
	  driver of the console. So the counters of the kernel are added to the
	  sums before the first character is printed, and only the sums are
	  printed.

	WHAT IS PRINTED

	All numbers are hexadecimal. README.md ("Reading the counters") explains
	the lines with an example.

	@cov p <code> <n> <m> <name>
		The kernel or a partition begins: the CRC-32 of its code and
		constants in the memory, the number of its counters, the number
		of the bytes with the bits of its decisions, and its name.
	@cov c +<i> <value> ...
		Counters: +<i> is the index of the next value, and may be
		anywhere in the line. Counters that are 0 are left out.
	@cov b +<i> <value> ...
		The bytes with the bits of the decisions, in the same way.
	@cov e <crc>
		The end of this program: the CRC-32 of all its counters, each as
		8 bytes, the lowest one first, and of all its bytes with bits.
	@cov end
		The end of all: nothing more is printed for the coverage.
*/

/*
	MISRA C:2025 Rule 5.10 deviation (this file): the linker gives the names
	__wrap_...() and __real_...() to the functions of --wrap, and
	__start_... and __stop_... to the ends of a section.
	MISRA C:2025 Rule 8.6, Rule 8.7 and Rule 8.11 deviation (this file): the
	linker defines __real_...(), __start_... and __stop_..., the linker
	script __pok_begin, all without a size; the calls of __wrap_...() are in
	the files of the kernel, under the names of its functions.
	MISRA C:2025 Rule 11.3 deviation (this file): the image of a partition
	is an array of bytes, whose headers are read through the structure types
	of ELF, and its counters are in the memory of the partition, which is an
	array of bytes too. Both are aligned for that.
	MISRA C:2025 Rule 11.4 deviation (this file): the sizes of the sections
	are the differences between the addresses of their ends.
	MISRA C:2025 Rule 11.5 deviation (this file): the allocator returns its
	memory as a pointer to void, which is converted to the type of the
	object allocated.
*/

#include <types.h>
#include <elf.h>
#include <cons.h>
#include <asp/alloc.h>
#include <asp/arch.h>
#include <asp/entries.h>
#include <asp/space.h>
#include <core/debug.h>
#include <core/loader.h>
#include <core/partition_arinc.h>
#include <core/sched.h>
#include <core/time.h>

/*
	The time between the last line with "DONE:" and the output: half a
	second, in ns. The process that prints that line still has something to
	do, such as STOP_SELF(), and so has the kernel: this counts too.
*/
#define COVERAGE_DELAY 500000000
// The base of the numbers in the output, and the digits of one of 64 bits.
#define HEX_BASE 16U
#define HEX_DIGITS_MAX 16U
/*
	A line of this length gets no further value, so that most lines fit into
	the 80 columns of a terminal.
*/
#define LINE_LENGTH 64U
/*
	The size of the buffer of a line. The longest one has LINE_LENGTH - 1
	characters and then gets an index and a value with all their digits; the
	line with the name of a program is shorter.
*/
#define LINE_SIZE 128U
/*
	The CRC-32 of IEEE 802.3, which coverage_report.py computes with zlib:
	its polynomial, with the bits in reverse order, and its value before the
	first byte.
*/
#define CRC_POLYNOMIAL 0xedb88320U
#define CRC_START 0xffffffffU
// The bits of a byte, and the bytes of a counter.
#define BYTE_BITS 8U
#define BYTE_MASK 0xffU
#define COUNTER_BYTES 8U

/*
	The header of a section of a 64-bit ELF file (System V ABI). The kernel
	has no type for it (<elf.h>): its loader needs only the segments. Here,
	the sections tell where a partition has its counters.
*/
typedef struct {
    uint32_t sh_name; // the index of its name in the table of the names
    uint32_t sh_type;
    uint64_t sh_flags;
    uint64_t sh_addr; // its address, as the partition sees it
    uint64_t sh_offset; // its place in the file
    uint64_t sh_size;
    uint32_t sh_link;
    uint32_t sh_info;
    uint64_t sh_addralign;
    uint64_t sh_entsize;
} elf_section_t;

/*
	The kernel or a partition. counters and bits are those that its code
	raises and sets. all_counters and all_bits are the sums of this file, in
	the memory of the kernel: they outlive the restarts of a partition, and
	they don't change while they are printed.
*/
typedef struct {
    const char *name;
    const uint8_t *code; // its code and constants in the memory
    size_t code_size;
    uint64_t *counters; // its counters in the memory
    size_t counters_n;
    uint8_t *bits; // the bits of its decisions in the memory
    size_t bits_n; // in bytes
    uint64_t *all_counters; // the sums over the times that it was loaded
    uint8_t *all_bits;
    pok_bool_t is_loaded; // it has counters in the memory
} program_t;

/*
	Where the kernel has its counters. __pok_begin, the start of its code,
	is from the linker script. The linker defines __start_<section> and
	__stop_<section> by itself, for the two sections in which the compiler
	has put the counters and the bits (kernel.lds).
*/
extern const uint8_t __pok_begin[];
extern uint64_t __start___llvm_prf_cnts[];
extern uint64_t __stop___llvm_prf_cnts[];
extern uint8_t __start___llvm_prf_bits[];
extern uint8_t __stop___llvm_prf_bits[];

// The five functions of the kernel, and what is called instead of them.
void __real_pok_sched_start(void);
void __wrap_pok_sched_start(void);
void __real_jet_loader_elf_load(uint8_t elf_id, jet_space_id space_id,
                                void (**entry)(void));
void __wrap_jet_loader_elf_load(uint8_t elf_id, jet_space_id space_id,
                                void (**entry)(void));
void __real_jet_console_write_partition(const char *s, size_t length);
void __wrap_jet_console_write_partition(const char *s, size_t length);
void __real_jet_on_tick(void);
void __wrap_jet_on_tick(void);
void __real_pok_fatal(const char *message);
void __wrap_pok_fatal(const char *message);

/*
	All programs, by the number of their space: 0 is the kernel, then the
	partitions. NULL before pok_sched_start(), and again after the output:
	then there is nothing to add up or to print.
*/
static program_t *programs = NULL;
// When the counters are to be printed; 0 as long as the test runs.
static pok_time_t output_time = 0;
/*
	The line that is being put together, and its length. The functions
	put_...() add to it, and end_line() prints it.
*/
static char line[LINE_SIZE];
static size_t line_length = 0U;

// Adds a character to the line.
static void put_char(char c)
{
    line[line_length] = c;
    line_length++;
}

// Adds a text to the line.
static void put_text(const char *text)
{
    for (size_t i = 0U; text[i] != '\0'; i++) {
        put_char(text[i]);
    }
}

/*
	Adds a number to the line, in hexadecimal and without zeros before it.
	The division gives the lowest digit first, so the digits are collected
	in text, and then written from the last to the first.
*/
static void put_number(uint64_t number)
{
    static const char digits[] = "0123456789abcdef";
    char text[HEX_DIGITS_MAX];
    size_t n = 0U;
    uint64_t rest = number;

    do {
        text[n] = digits[rest % HEX_BASE];
        rest /= HEX_BASE;
        n++;
    } while (rest != 0U);
    while (n > 0U) {
        n--;
        put_char(text[n]);
    }
}

// Prints the line, through the function of the kernel, and begins a new one.
static void end_line(void)
{
    put_char('\n');
    (void) jet_console_write(line, line_length);
    line_length = 0U;
}

/*
	The CRC with one more byte: one bit after the other, without a table,
	since this runs only once.
*/
static uint32_t crc_add(uint32_t crc, uint8_t byte)
{
    uint32_t result = crc ^ byte;

    for (uint32_t i = 0U; i < BYTE_BITS; i++) {
        if ((result & 1U) != 0U) {
            result = (result >> 1U) ^ CRC_POLYNOMIAL;
        } else {
            result >>= 1U;
        }
    }
    return result;
}

/*
	The checksum of the code and the constants of a program. The text on the
	console has only the numbers of the counters: which lines of which
	source a counter belongs to is in the ELF file. With this checksum,
	coverage_report.py finds the ELF file, and notices if the text is of
	another build, whose counters would mean something else.
*/
static uint32_t code_crc(const program_t *program)
{
    uint32_t crc = CRC_START;

    for (size_t i = 0U; i < program->code_size; i++) {
        crc = crc_add(crc, program->code[i]);
    }
    return ~crc;
}

/*
	The checksum of all sums of a program, also of those that are 0 and
	aren't printed. A serial line can lose or change a character:
	coverage_report.py computes the checksum of what it has read, and
	refuses the text if it isn't the same.
*/
static uint32_t values_crc(const program_t *program)
{
    uint32_t crc = CRC_START;

    for (size_t i = 0U; i < program->counters_n; i++) {
        uint64_t rest = program->all_counters[i];

        // The lowest byte first, in whatever order the processor has them.
        for (uint32_t k = 0U; k < COUNTER_BYTES; k++) {
            crc = crc_add(crc, (uint8_t)(rest & BYTE_MASK));
            rest >>= BYTE_BITS;
        }
    }
    for (size_t i = 0U; i < program->bits_n; i++) {
        crc = crc_add(crc, program->all_bits[i]);
    }
    return ~crc;
}

/*
	Adds the value with the index i to the lines of a kind: 'c' for the
	counters, 'b' for the bytes with bits. Most values are 0, so these are
	left out: that makes the text about ten times shorter, which matters on
	a serial line.

	A value belongs to the index after the last one. Where values were left
	out, and at the start of a line, "+" and the index stand before the
	value. next is the index that the value has without that. Returns next
	for the call after this one.
*/
static size_t put_value(char kind, size_t i, uint64_t value, size_t next)
{
    size_t result = next;

    if (value != 0U) {
        if (line_length >= LINE_LENGTH) {
            end_line();
        }
        if (line_length == 0U) {
            put_text("@cov ");
            put_char(kind);
            put_text(" +");
            put_number(i);
        } else if (i != next) {
            put_text(" +");
            put_number(i);
        } else {
            // It follows the last value.
        }
        put_char(' ');
        put_number(value);
        result = i + 1U;
    }
    return result;
}

// Prints the sums of a program: the lines from "@cov p" to "@cov e".
static void put_program(const program_t *program)
{
    size_t next = 0U;

    put_text("@cov p ");
    put_number(code_crc(program));
    put_char(' ');
    put_number(program->counters_n);
    put_char(' ');
    put_number(program->bits_n);
    put_char(' ');
    put_text(program->name);
    end_line();

    for (size_t i = 0U; i < program->counters_n; i++) {
        next = put_value('c', i, program->all_counters[i], next);
    }
    if (line_length > 0U) {
        end_line();
    }
    next = 0U;
    for (size_t i = 0U; i < program->bits_n; i++) {
        next = put_value('b', i, program->all_bits[i], next);
    }
    if (line_length > 0U) {
        end_line();
    }

    put_text("@cov e ");
    put_number(values_crc(program));
    end_line();
}

/*
	Adds the counters in the memory of a program to its sums, and sets them
	to 0. So it doesn't matter how often this is called: what was added once
	isn't added again. A bit of a decision is set or not, so the bits are
	combined, not added.
*/
static void add_up(program_t *program)
{
    if (program->is_loaded) {
        for (size_t i = 0U; i < program->counters_n; i++) {
            program->all_counters[i] += program->counters[i];
            program->counters[i] = 0U;
        }
        for (size_t i = 0U; i < program->bits_n; i++) {
            program->all_bits[i] |= program->bits[i];
            program->bits[i] = 0U;
        }
    }
}

/*
	Prints the counters of all programs, once. The caller has disabled the
	preemption: nothing else runs, counts or prints in between.
*/
static void put_all(void)
{
    if (programs != NULL) {
        // First all sums, beginning with the kernel's.
        for (size_t i = 0U; i <= pok_partitions_arinc_n; i++) {
            add_up(&programs[i]);
        }
        // The output runs code of the kernel, but its sums don't change now. It
        // is long and the interrupts are disabled: it goes past the buffer.
        jet_console_set_direct(TRUE);
        for (size_t i = 0U; i <= pok_partitions_arinc_n; i++) {
            if (programs[i].is_loaded) {
                put_program(&programs[i]);
            }
        }
        put_text("@cov end");
        end_line();
        jet_console_set_direct(FALSE);
        programs = NULL;
    }
}

/*
	Takes the memory for the sums of a program from the heap of the kernel,
	and sets them to 0: on a board, the RAM isn't 0 after the power is
	switched on.
*/
static void prepare_sums(program_t *program)
{
    program->all_counters = (uint64_t *)ja_mem_alloc_aligned(
        program->counters_n * sizeof(uint64_t), sizeof(uint64_t));
    program->all_bits = (uint8_t *)ja_mem_alloc_aligned(program->bits_n, 1U);
    for (size_t i = 0U; i < program->counters_n; i++) {
        program->all_counters[i] = 0U;
    }
    for (size_t i = 0U; i < program->bits_n; i++) {
        program->all_bits[i] = 0U;
    }
}

// Describes the kernel: the linker knows where its counters are.
static void prepare_kernel(program_t *program)
{
    program->name = "kernel";
    program->code = __pok_begin;
    program->code_size = (size_t)((uintptr_t)__start___llvm_prf_cnts -
                                  (uintptr_t)__pok_begin);
    program->counters = __start___llvm_prf_cnts;
    program->counters_n = (size_t)((uintptr_t)__stop___llvm_prf_cnts -
                                   (uintptr_t)__start___llvm_prf_cnts) /
        sizeof(uint64_t);
    program->bits = __start___llvm_prf_bits;
    program->bits_n = (size_t)((uintptr_t)__stop___llvm_prf_bits -
                               (uintptr_t)__start___llvm_prf_bits);
    program->is_loaded = TRUE;
    prepare_sums(program);
}

/*
	Whether two strings are the same. This isn't strcmp(), because the
	kernel's one has counters: the report would show it as tested.
*/
static pok_bool_t is_same(const char *a, const char *b)
{
    size_t i = 0U;

    while ((a[i] == b[i]) && (a[i] != '\0')) {
        i++;
    }
    return a[i] == b[i];
}

/*
	Finds a section in the ELF file of a partition by its name; NULL if
	there is none. The files in the kernel have no symbols any more
	(llvm-objcopy --strip-all, misc/make/RULES.partition), but still the
	headers of their sections: a table, whose place is in the header of the
	file. The names are in a section of their own.
*/
static const elf_section_t *section_of(const char *image, const char *name)
{
    const Elf_Ehdr *header = (const Elf_Ehdr *)image;
    const elf_section_t *sections =
        (const elf_section_t *)&image[header->e_shoff];
    const char *names = &image[sections[header->e_shstrndx].sh_offset];
    const elf_section_t *section = NULL;

    for (size_t i = 0U; i < header->e_shnum; i++) {
        if (is_same(&names[sections[i].sh_name], name)) {
            section = &sections[i];
        }
    }
    return section;
}

/*
	The ELF file from which the kernel loads the partition of a space. The
	kernel has them one after the other, in the order of the spaces, which
	begin with 1.
*/
static const char *image_of(jet_space_id space_id)
{
    const char *image = __archive2_begin;

    for (size_t i = 1U; i < space_id; i++) {
        image = &image[pok_elf_sizes[i - 1U]];
    }
    return image;
}

/*
	Describes a partition. Its ELF file has the addresses that the partition
	sees, from layout.user_addr on. The kernel sees the same memory from
	layout.kernel_addr on, and reads the counters there.

	Its memory has no counters yet, only what happens to be in the RAM:
	is_loaded stays FALSE until the kernel has loaded it.
*/
static void prepare_partition(program_t *program,
                              const pok_partition_t *partition)
{
    const char *image = image_of(partition->space_id);
    const elf_section_t *text = section_of(image, ".text");
    const elf_section_t *counters = section_of(image, "__llvm_prf_cnts");
    const elf_section_t *bits = section_of(image, "__llvm_prf_bits");
    jet_space_layout_t layout;
    uintptr_t start;

    if ((text == NULL) || (counters == NULL) || (bits == NULL)) {
        __real_pok_fatal("COVERAGE=1: a partition has no counters\n");
    } else {
        ja_space_layout_get(partition->space_id, &layout);
        start = (uintptr_t)layout.user_addr;
        program->name = partition->name;
        program->code =
            (const uint8_t *)&layout.kernel_addr[text->sh_addr - start];
        program->code_size = counters->sh_addr - text->sh_addr;
        program->counters =
            (uint64_t *)&layout.kernel_addr[counters->sh_addr - start];
        program->counters_n = counters->sh_size / sizeof(uint64_t);
        program->bits = (uint8_t *)&layout.kernel_addr[bits->sh_addr - start];
        program->bits_n = bits->sh_size;
        program->is_loaded = FALSE;
        prepare_sums(program);
    }
}

/*
	STEP 1, instead of pok_sched_start(): the end of the kernel's start.

	The spaces of the partitions are known now, and no partition runs yet:
	the right moment to find all counters, and to take the memory for the
	sums. The kernel itself has been counting since its first function.
*/
void __wrap_pok_sched_start(void)
{
    program_t *all = (program_t *)ja_mem_alloc_aligned(
        ((size_t)pok_partitions_arinc_n + 1U) * sizeof(program_t),
        sizeof(uint64_t));

    prepare_kernel(&all[0]);
    for (size_t i = 0U; i < pok_partitions_arinc_n; i++) {
        const pok_partition_t *partition = &pok_partitions_arinc[i].base_part;

        prepare_partition(&all[partition->space_id], partition);
    }
    programs = all;
    __real_pok_sched_start();
}

/*
	STEP 2, instead of jet_loader_elf_load(): the load of a partition, at
	its first start and at each restart.

	The loader copies the ELF file into the memory of the partition, and so
	sets its counters to 0. What the partition has counted until now is
	therefore added to the sums first. At the first load there is nothing to
	add yet (is_loaded).
*/
void __wrap_jet_loader_elf_load(uint8_t elf_id, jet_space_id space_id,
                                void (**entry)(void))
{
    if (programs != NULL) {
        add_up(&programs[space_id]);
    }
    __real_jet_loader_elf_load(elf_id, space_id, entry);
    // Only now: before the first load is complete, there are no counters.
    if (programs != NULL) {
        programs[space_id].is_loaded = TRUE;
    }
}

/*
	STEP 3, instead of jet_console_write_partition(): all output of the
	partitions. It is called with interrupts enabled.

	It is printed as always, and then searched for "DONE:". Each partition
	of a test prints this once, in its last line. When there were as many as
	there are partitions, the test is over, and the time for the output of
	the counters is set.

	A line may come in several pieces, so matched and partitions_done keep
	their values from one call to the next.

	A long text is searched in parts, so that the interrupts are never
	disabled for more characters than the kernel itself prints at once. If
	it were searched as a whole, the next slot could begin late.
*/
void __wrap_jet_console_write_partition(const char *s, size_t length)
{
    static const char done[] = "DONE:";
    static size_t matched = 0U; // the characters of done that were written
    static uint32_t partitions_done = 0U;
    size_t start = 0U; // the first character of the next part

    __real_jet_console_write_partition(s, length);
    while (start < length) {
        size_t end = length;

        if ((length - start) > CONS_WRITE_SIZE) {
            end = start + CONS_WRITE_SIZE;
        }
        // Another partition could print while this part is searched.
        ja_preempt_disable();
        for (size_t i = start; i < end; i++) {
            if (s[i] == done[matched]) {
                matched++;
            } else if (s[i] == done[0]) {
                matched = 1U;
            } else {
                matched = 0U;
            }
            if (done[matched] == '\0') {
                matched = 0U;
                partitions_done++;
                if (partitions_done == pok_partitions_arinc_n) {
                    output_time = jet_system_time() + COVERAGE_DELAY;
                }
            }
        }
        ja_preempt_enable();
        start = end;
    }
}

/*
	STEP 4, instead of jet_on_tick(): the timer interrupt, which prints the
	counters when their time has come.

	Why not right after the last "DONE:": what follows it belongs to the
	test too (COVERAGE_DELAY). Why the timer interrupt: it comes even if no
	partition does anything any more, and the preemption is disabled in it,
	so that no other output gets in between.

	Afterwards the interrupt is handled as always, and the system goes on.
*/
void __wrap_jet_on_tick(void)
{
    if ((output_time != 0) && (jet_system_time() >= output_time)) {
        output_time = 0;
        put_all();
    }
    __real_jet_on_tick();
}

/*
	STEP 5, instead of pok_fatal(): a fatal error, if there is one.

	The kernel's function prints its message and never returns, so the
	counters are printed before it. They show what has run up to the error.
*/
void __wrap_pok_fatal(const char *message)
{
    ja_preempt_disable();
    put_all();
    __real_pok_fatal(message);
}
