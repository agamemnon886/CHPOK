JetOS is a real-time operating system for avionics applications. It was started as a fork of [POK](http://pok.tuxfamily.org/) that is an open source ARINC-653 compliant real-time operating system. All the changes made are provided as open source software under GPLv3 license.

Since then, code has been significantly rewritten and the new operating system have got a new name: *JetOS*.

The key new features include:
* preemptible kernel;
* APEX services complying to ARINC-653 part 1 specification;
* IO partitions with UDP/IP networking stack and device drivers.

JetOS supports x86_64 and arm64 (AArch64).

## Source tree

    jetos/                JetOS
      kernel/             the kernel
        core/             the kernel proper: independent of the processor
                          and of the board
        fs/               the volumes, and the file system that keeps them in
                          RAM (see "Volumes and files")
        debug/            GDB server, monitor, readline
        include/          its headers
        coverage/         prints what the tests have run (see "Coverage")
      csps/<arch>/        CPU support packages: x86_64, arm64
      csps/common/        their code that is the same on both
      bsps/<board>/       board support packages: x86_64-qemu, arm64-qemu
      libs/               the libraries of the partitions
        libface/          the health monitoring of FACE
        libarinc653/      the ARINC 653 APEX
        libcore/          the system calls, the start of a partition
        libc/, libm/      the C library and the mathematical library
        include/          its headers: posix/ has those of C and POSIX that
                          the kernel and the hypervisor use too, x86_64/ and
                          arm64/ what depends on the processor
      syspart/            drivers and network components of system
                          partitions (x86_64)
      examples/, benchmark/
    hypervisor/           the hypervisor (see "Hypervisor")
      core/               independent of the processor and of the board
      include/            its headers
      csps/<arch>/        CPU support packages (SVM, EL2)
      csps/common/        their code that is the same on both
      bsps/<board>/       board support packages: the devices of the
                          board and the virtual devices of the VMs
      scripts/            read its configuration, write its CRC
      examples/           configurations with virtual machines
    misc/
      make/               the common parts of the Makefiles
      scripts/            the scripts of the build; each directory has a
                          README:
        generate/         make deployment.c and GDB_commands
        check_source/     check the C files, their headers and requirements
        check_image/      check the machine code of the images
        stack_usage/      work out how much of its stacks an image needs
        coverage/         make the report of the coverage
        network_demo/     the part of syspart-net-demo on the computer
        common/           what the scripts of several directories use
      templates/          what the scripts make files of
      configs/docs/       the settings that all documents share
      docker/             the build image
    tests/                tests that run in QEMU (see "Testing")
    build/                everything that is built (not in git)

A CPU support package or a board support package has its C and assembly files
in `src/`, its headers in `include/` and its linker scripts in `ldscripts/`.
The headers in `include/private/` are for the files of the package itself. A
board describes itself in `bsp.mk`, see "The Makefiles". Each package and each
library has a directory `docs/` with the settings of its documents, and four of
them also have system requirements there, see "System requirements" and
"Function documentation".

The kernel and the hypervisor are separate programs under different licences
(the hypervisor is BSD-only), so they share only code under the BSD-2-Clause
or POK licence. It is in `jetos/`, and the hypervisor has symbolic links to
it:

| What they share | Place | Link in `hypervisor/` |
|---|---|---|
| the formatter of `printf()` | `jetos/kernel/core/format.c` | `core/format.c` |
| `memcpy()` and `memset()`, in assembly | `jetos/csps/<arch>/src/memcpy.S`, `memset.S` | `csps/<arch>/src/` |
| their headers, those of the device tree and of Multiboot | `jetos/kernel/include/common/` | `include/common` |
| the registers and instructions of the processor | `jetos/csps/<arch>/include/cpu/` | `csps/<arch>/include/cpu` |
| the registers of the devices of the board | `jetos/bsps/<board>/include/dev/` | `bsps/<board>/include/dev` |
| `<stdarg.h>`, `<stdbool.h>`, `<stddef.h>`, `<stdint.h>` | `jetos/libs/include/posix/` | `include/` |

These places hold only files under one of the two licences, as does all of
`jetos/libs/include/posix/`. The build stops if a file that is compiled into the
hypervisor has the GPL.

The headers of the system calls, `jetos/kernel/include/uapi`, are also there for
the partitions: `jetos/libs/include/uapi` has links to them.
`syscall_map_arinc.h` has both sides of each system call, that of the kernel and
that of the libraries, next to each other: they must have the same arguments, in
the same order, and no tool compares them. A new system call needs its ID in
`syscall_types.h`, both sides in `syscall_map_arinc.h`, and a line
`SYSCALL_ENTRY` in `jetos/kernel/core/syscall.c`.

The links are part of the repository, so it has to be in a file system that has
symbolic links, as those of Linux and macOS.

The services of the kernel return `EOK` (0) or an error number of POSIX,
defined in `jetos/libs/include/posix/errno.h`, the `<errno.h>` of the kernel, of
the libraries and of the partitions; the ARINC 653 APEX services of
`libarinc653` turn them into the return codes of ARINC 653, and the functions of
the system partitions' components return them as well.

### Where the files were before

On 2026-12-26 the files moved into this tree. The older notes in the files
(`Modified by ...`) still have the old names; `git log --follow <file>` shows
the history of a file from before the move.

| Before | Now |
|---|---|
| `kernel/core`, `kernel/debug`, `kernel/include` | `jetos/kernel/` |
| `kernel/csps/<arch>`: `*.c` and `*.S`, `*.h`, `include/` | `jetos/csps/<arch>`: `src/`, `include/private/`, `include/` |
| `kernel/csps/common` | `jetos/csps/common/src` |
| `kernel/bsps/<board>`: `*.c`, `*.h`, `include/`, `ldscripts/` | `jetos/bsps/<board>`: `src/`, `include/private/`, `include/`, `ldscripts/` |
| `common/*.c`, `include/common` | `jetos/kernel/core`, `jetos/kernel/include/common` |
| `include/csps/<arch>/cpu`, `include/bsps/<board>/dev` | `jetos/csps/<arch>/include/cpu`, `jetos/bsps/<board>/include/dev` |
| `posix/include` | `jetos/libs/include/posix` |
| `libpok/include`, `libpok/arch/<arch>/include` | `jetos/libs/include`, `jetos/libs/include/<arch>`; the copied headers in `uapi` are links |
| `libpok/libarinc653`, `libcore`, `libc`, `libm` | `jetos/libs/` |
| `libpok/arch/<arch>/syscall.c` | `jetos/libs/libcore/<arch>/syscall.c` |
| `syspart`, `examples`, `benchmark` | `jetos/` |
| `examples/hv-two-vms` | `hypervisor/examples/hv-two-vms` |
| `hypervisor/core/include` | `hypervisor/include` |
| `hypervisor/csps/<arch>`, `csps/common`, `bsps/<board>`: `*.c`, `*.S`, `hv.lds` | the same directories: `src/`, `ldscripts/` |
| `hypervisor/hvconfig.py`, `hvcrc.py`, `config.xsd`, `templates/hv_config.c.tpl` | `hypervisor/scripts/` |
| `misc/*.py`, `misc/*.sh`, `misc/docs/trace.py` | the directories of `misc/scripts` |
| `misc/arinc653_xml_conf.py`, `chpok_configuration.py`, `template_generation.py` | `config_reader.py`, `config_data.py`, `template.py` in `misc/scripts/generate` |
| `misc/docs/Doxyfile.<component>_SRD`, `_SDD` | `docs/` of the package or library |
| `misc/docs`: `Doxyfile.common`, `.srd`, `.sdd`, `DoxygenLayout.xml`, `groups.dox`, `srqs.xsl` | `misc/configs/docs` |
| `docs/SRQs`: `jetos`, `hypervisor`, `libc`, `libm` | `docs/` of `jetos/kernel`, `hypervisor`, `jetos/libs/libc`, `jetos/libs/libm` |
| `tests/coverage/coverage.c`, `tests/coverage/report.py` | `jetos/kernel/coverage/coverage.c`, `misc/scripts/coverage/coverage_report.py` |
| `docs/images` | `jetos/kernel/coverage/images` |

## Building

Examples are built with `make`, which runs the build in a Docker container
(see `misc/docker/Dockerfile`), so only `make` and Docker are needed, on
Linux or macOS. The image also has Doxygen, LaTeX and the DocBook tools
for the function documentation and the system requirements (`make docs`,
see "System requirements" and "Function documentation"): its first build
downloads TeX and compiles Doxygen, which takes several minutes.

On macOS with [Colima](https://github.com/abiosoft/colima) as the Docker
runtime, start it and build the Docker build image first:

    colima start             # start the Docker VM
    make docker-image        # (re)build the build image

Then build JetOS with its examples, the hypervisor and the tests, or only a
part of them:

    make                     # all three for x86_64 (board x86_64-qemu)
    make BSP=arm64-qemu      # all three for arm64 (board arm64-qemu)
    make jetos               # only jetos/ (or: make hypervisor, make tests)
    make memblocks           # one example
    make benchmarks          # the benchmarks, which make alone leaves out
    make help                # other targets and options

Everything that is built goes into `build/`, nothing into the sources (the
container can only read them): `build/<board>/` has the files of a board,
each in the directory that its source has in the source tree, and the
libraries in `lib/`. The builds of both boards, those with `SANITIZE=1`
(`build/<board>-sanitize/`) and those with `COVERAGE=1`
(`build/<board>-coverage/`) are next to each other, and can run at the same
time; a second build of the same one waits for the first. `V=1` shows every
command of the compiler and of the linker.

Every Python script of the source tree shows with `--help`, and also when it
is started without arguments, what it is for and how to run it.

The compiler is clang, for both architectures (`--target=`), with the
linker `ld.lld` and the binary tools of LLVM; no GCC and no run-time
library of a compiler is used. The top-level `Makefile` has the version
(23.1.8, which `misc/docker/Dockerfile` installs from the official release;
the build stops with any other) and all options:

| Variable | The options of |
|---|---|
| `COMMON_CFLAGS` | every C file |
| `JETOS_CFLAGS` | the kernel with its packages (`jetos/kernel`, `jetos/csps`, `jetos/bsps`) |
| `LIBS_CFLAGS` | the libraries of the partitions (`jetos/libs`, `jetos/syspart`) |
| `PARTITION_CFLAGS` | the partitions: tests, examples and benchmarks |
| `HV_CFLAGS` | the hypervisor with its packages |
| `COMMON_ASFLAGS` | every assembly file |
| `COMMON_LDFLAGS` | every image |
| `JETOS_LDFLAGS`, `PARTITION_LDFLAGS`, `HV_LDFLAGS` | the images of the kernel (`pok.elf`), of a partition (`part.elf`) and of the hypervisor (`hv.elf`): the linker script |

The Makefile of each component puts its options together in one line, for
example that of the kernel:

    CFLAGS := $(COMMON_CFLAGS) $(JETOS_CFLAGS)

The build stops if a Makefile sets an option in any other way or has no such
line, and also with `make CFLAGS=...`. If an option changes, everything that has
it is built again.

All code is C17. A GNU extension is an error, except those with a reserved name
(`__asm__`, `__attribute__`, `__typeof__`) and one expression that is marked
with `__extension__` (`read_sysreg()`). A warning stops the build too, and
nothing is optimized. The options of the C files:

| What they fix | Options |
|---|---|
| The target: processor, ABI and code model by name, no instructions for the protection of branches | x86_64: `--target=x86_64-unknown-none-elf -march=x86-64 -mtune=generic -mcmodel=small -fcf-protection=none`; arm64: `--target=aarch64-unknown-none-elf -mcpu=cortex-a53 -mtune=cortex-a53 -mabi=aapcs -mcmodel=small -mno-outline-atomics -mbranch-protection=none` |
| The language, without a header or a function of the compiler | `-std=c17 -pedantic-errors -Wall -Wextra -Werror -Wdate-time -Wvla -ffreestanding -fno-builtin -nostdinc` |
| No builtin of the compiler (see below) | `--config=misc/configs/build/forbidden_builtins.cfg` |
| The layout of data; a plain `char` is signed on both architectures | `-fsigned-char -fno-short-enums -fno-short-wchar -fsigned-bitfields` |
| Code that follows the source: every call is a call, every function has a frame, a `switch` is made of comparisons | `-O0 -fno-inline -fno-optimize-sibling-calls -fno-omit-frame-pointer -mno-omit-leaf-frame-pointer -fno-jump-tables` |
| What the compiler doesn't take for granted: aliasing, overflow, null pointers | `-fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks` |
| Floating-point operations as they are written | `-ffp-contract=off -fno-fast-math -fsigned-zeros -fno-associative-math -fno-reciprocal-math` |
| Nothing that the source doesn't ask for | `-fno-common -fno-exceptions -fno-rtti -fno-use-cxa-atexit -fno-stack-protector -fno-pic -fno-pie -fno-asynchronous-unwind-tables -fno-unwind-tables -fno-addrsig` |
| Debug information that doesn't depend on the place of the source tree, and the stack of each function (a `.su` file next to the object) | `-g -gdwarf-5 -ffile-prefix-map=<root>/=/src/ -ffile-compilation-dir=/src -fstack-usage` |
| A function that uses too much of the stack by itself is an error: more than 512 bytes in the kernel and the hypervisor, 2048 in the libraries of the partitions, 4096 in a partition (4096 everywhere with `SANITIZE=1` and `COVERAGE=1`) | `-Wframe-larger-than=<bytes>` |
| Only the kernel and the hypervisor: no floating-point registers; no red zone on x86_64, no unaligned accesses on arm64 | `-mgeneral-regs-only` and `-mno-red-zone` or `-mstrict-align` |
| Only the partitions: the rounding direction and the exceptions of `<fenv.h>`, operations in the format of their type | `-ffp-model=strict -ffp-eval-method=source` |
| No effect on the code: the names of the headers of each file, for `make` (a `.d` file next to the object) | `-MMD -MP` |

No code uses a builtin of the compiler (`__builtin_bswap32()`, ...): what it
does isn't in any source that could be reviewed and tested. clang has no option
that forbids them (`-fno-builtin` is only about functions with the names of the
standard library), so the file `misc/configs/build/forbidden_builtins.cfg` has
an option `-D__builtin_<name>=ERROR_<name>_forbidden` for each one, and a use
stops the build: "call to undeclared function 'ERROR_bswap32_forbidden'". Five
are allowed, as `<stdarg.h>` and `<stddef.h>` can't be written without them:
`va_start`, `va_arg`, `va_end`, `va_copy` and `offsetof`. Those of
`BUILTINS_IN_USE` in the top-level `Makefile` are forbidden only in the kernel
and in the hypervisor, because older code of the partitions still uses them
(`<math.h>`, `<float.h>`, `libm` and `tests/libm`). The list is for the version
of LLVM that the build asks for: another one may have other builtins.

`SANITIZE=1` adds `-fsanitize=undefined -fsanitize=signed-integer-overflow
-fsanitize-trap=undefined` and leaves out `-fno-delete-null-pointer-checks`,
with which an addition to a null pointer wouldn't be checked. `COVERAGE=1`
adds `-fprofile-instr-generate -fcoverage-mapping -fcoverage-mcdc
-fprofile-update=atomic` to the options of the kernel and of the libraries
of the partitions, and `--wrap=<function>` for five functions of the kernel to
the link of its image, see "Coverage". The assembly
files have the options of the target, of the warnings and of the debug
information, and `-Wa,--fatal-warnings -Wa,--noexecstack`. The linker
changes no instruction (`--no-relax`), reports every section that the linker
script doesn't name (`--orphan-handling=error`) and writes the map of each
image next to it (`pok.elf.map`, `part.elf.map`, `hv.elf.map`), with the
objects that use each symbol. The images of the kernel and of the hypervisor
have all objects of their libraries (`--whole-archive`), also those that
nothing refers to, so that no file is left out silently; a partition has the
objects of its libraries that it uses. A symbol that two libraries define is an
error.

clang still computes both sides of a conditional expression whose sides are
constant expressions (`c ? huge * huge : tiny * tiny`) and raises the
exceptions of both, also with `-ffp-model=strict`: such an operation has to
be in an `if` statement.

Some constructs of C promise the compiler something that nothing checks: if
the promise is broken, the behaviour is undefined, and no warning and no test
has to show it. The code does without them, and without what would hide
something from a review or change the options above.
`misc/scripts/check_source/constructs.py` looks for them in every C file that is
compiled, generated ones included, and in every header that it includes, and one
that it finds stops the build:

| Construct | Why |
|---|---|
| `restrict` | two pointers to the same object |
| `_Noreturn`, `noreturn`, the attribute `noreturn` | a function that returns all the same |
| `static` in the brackets of an array parameter (`int a[static 4]`) | an array with fewer elements |
| `__builtin_unreachable()`, `__builtin_assume()`, `__builtin_assume_aligned()` | a place that is reached, a condition that is false |
| Any attribute but `aligned`, `cold`, `format`, `noinline`, `packed` and `weak` | `nonnull`, `pure`, `const`, `malloc` and others are such promises |
| `alloca()` | the use of the stack has no bound |
| `_Atomic`, the builtins `__atomic_...` and `__sync_...` | only for one lock of the hypervisor and one barrier of syspart |
| `inline` without `static` | the function that is called may be another definition |
| `_Generic` | a review can't see which function is called |
| A pragma but `STDC FENV_ACCESS ON`, `_Pragma` | it may change the options of the compiler |

The few places that need one all the same are listed in that file, with the
reason. The compiler itself reports arrays of variable length, `__DATE__` and
`__TIME__`. A function that never returns is declared like any other one, with
a comment; `<stdnoreturn.h>` is there for applications outside this tree.

The partitions are in the kernel's image without their symbols and debug
sections; GDB reads those from the `part.elf` of each partition.

After the link of an image (`pok.elf`, `part.elf`, `hv.elf`), its machine
code is checked, see "The machine code".

The resulting kernel image `build/<board>/jetos/examples/<name>/pok.elf` runs in
QEMU (Ctrl-A X quits):

    make -C jetos/examples/memblocks run            # builds it first
    make -C jetos/examples/memblocks run BSP=arm64-qemu

or, without make:

    qemu-system-x86_64 -vga none -m 1G -nographic \
        -kernel build/x86_64-qemu/jetos/examples/memblocks/pok.elf
    qemu-system-aarch64 -M virt -cpu cortex-a53 -m 1G -nographic \
        -kernel build/arm64-qemu/jetos/examples/memblocks/pok.elf

### The Makefiles

The top-level Makefile has the options and builds the directories `jetos/`,
`hypervisor/` and `tests/`. Every directory in them that is built has a short
Makefile, which says what is below it or what it consists of:

    make -C jetos            # kernel, csps, bsps, libs, syspart; then examples
    make -C hypervisor       # core, csps, bsps; then examples
    make -C tests            # all tests; then those of the hypervisor

How it is built is in `misc/make`:

| File | What it has |
|---|---|
| `RULES` | how directories are built, files are compiled and libraries are made; every Makefile includes it as its last line |
| `RULES.project` | a project (an example, a test or a benchmark): the image of a kernel (`pok.elf`) with the images of its partitions |
| `RULES.partition` | the image of one partition (`part.elf`) |
| `RULES.hypervisor` | the hypervisor with the virtual machines of a configuration (`hv.elf`) |
| `config.mk` | what all others need to know: the board, the directories, the libraries |
| `docs.mk` | the documents |

The Makefile of a directory with other directories names those that are built.
If some of them need what the others make, `LAST` has their names:

    SUBDIRS := core csps bsps examples
    LAST := examples
    include ../misc/make/RULES

The Makefile of a library has its name, its options and its C and assembly
files. If it has headers for itself, `PRIVATE` names their directories:

    LIBRARY := kernel
    CFLAGS := $(COMMON_CFLAGS) $(JETOS_CFLAGS)
    SOURCES := $(sort $(wildcard core/*.c)) $(sort $(wildcard debug/*.c))
    include ../../misc/make/RULES

The Makefile of a project has the directories of its partitions, in the order
of `config.xml`, their options, and what isn't as usual:

    PARTITIONS := P1 P2
    CFLAGS := $(COMMON_CFLAGS) $(PARTITION_CFLAGS)
    include ../../../misc/make/RULES

| Variable | Meaning |
|---|---|
| `PARTITIONS` | the partitions; each directory has a `config.xml` and its C files in `src/` |
| `CFLAGS` | the options of their C files, always as above. The files that the build makes for the kernel (`deployment.c`) have those of the kernel |
| `<partition>_DIRS` | other directories with C files of a partition than `<partition>/src` |
| `SYSTEM_PARTITIONS` | the partitions that use `jetos/syspart/` (`System="true"` in their `config.xml`) |
| `CONFIG` | another configuration than `config.xml` |
| `BOARDS` | the only boards that the project is for |
| `KERNEL_DEFINES` | macros for the kernel: the project then gets a kernel of its own, compiled with them |

The Makefile of a configuration of the hypervisor (see "Hypervisor") has its
name and the options of the C file that is made of it. The projects of its
virtual machines are built first:

    HV_CONFIG := config.xml
    CFLAGS := $(COMMON_CFLAGS) $(HV_CFLAGS)
    include ../../../misc/make/RULES

`misc/scripts/generate/deployment.py` makes the files of a project that its
configuration gives: `deployment.c` for the kernel and for each partition,
`GDB_commands`, and the archive of the partitions that is linked into the
kernel's image. `make` runs it only if a `config.xml`, a template or a partition
has changed.

The schema `misc/scripts/generate/config.xsd` has all elements and attributes
of a `config.xml`, and says what each of them means. A file that doesn't fit it,
for example because a name has a typing mistake, stops the build. The message
has the name of the file and the number of the line. What a schema can't check
is checked next: a port, for example, has to be the end of exactly one
`<Channel>`, and a partition can only name memory blocks that the project has.
`make config-test` checks all this with wrong configurations (`tests/config`).

`config.xml` has the configuration data that ARINC 653 asks for, in a format of
its own:

| Data of ARINC 653 | In `config.xml` |
|---|---|
| The name of the module | `Name` of `<chpok-configuration>`. The kernel writes it on the console when it starts |
| The partitions of the module | `<Partitions>`, with a `config.xml` for each partition |
| The schedule, and the time windows of the partitions | `<Schedule>` and `<Slot>`, with `Duration` and `PeriodicProcessingStart`. A window begins where the one before it ends |
| The tables of the health monitor | `<System_HM_Table>` and `<Module_HM_Table>` for the module, `<HM_Table>` for a partition |
| The name and the identifier of a partition | `Name` and `Identifier` of `<Definition>` |
| Its memory | `<Memory>` and `<Memory_Blocks>` |
| Its period and its duration | the length of the whole schedule, and the sum of its windows (`GET_PARTITION_STATUS()`) |
| Its ports, and the channels between them | `<ARINC653_Ports>`, `<Connection_Table>` |
| Its processor cores | always one |

There are these limits:

| In `config.xml` | At most |
|---|---|
| Partitions | 32 |
| The name of the module, a partition, a port, a memory block or a volume | 30 characters |
| `Identifier` of a partition | 255 |
| `<Slot>` | 255, each of at least 1 ms, and 365 days together |
| `<Channel>` | 255 between queuing ports and 255 between sampling ports |
| `<Port_Range>` | I/O ports from 0 to 0xffff, at most 1024 of them for each partition; see "I/O ports" |
| `Count` of `<Threads>` | 128 processes and threads, without the one that runs `main()` and the error handler |
| `TimeSlice` of `<Threads>` | from 100 µs to 1 s, only in a POSIX partition |
| `Keys` of `<Threads>` | 128, only in a POSIX partition |
| `Count` of `<Timers>` | 256, only in a POSIX partition |
| `<Semaphore>` of `<Named_Semaphores>` | 256, only in a POSIX partition; a name is a slash and up to 254 letters, digits, points, hyphens and underscores |
| `<Message_Queue>` of `<Message_Queues>` | 256, only in a POSIX partition; the names are like those of semaphores, and the limits of a message are those of a port |
| `Count` of `<ARINC653_Buffers>`, `<ARINC653_Blackboards>`, `<ARINC653_Semaphores>`, `<ARINC653_Events>`, `<ARINC653_Mutexes>` | 256 each |
| `MaxMessageSize` and `MaxNbMessage` of a port | 8192 bytes and 512 messages |
| `MainStack` of `<Memory>` | at least 4 KiB, and not more than `Stacks` (in a POSIX partition, 8 KiB less, and in one with `<Timers>` 16 KiB) |
| `Bytes` and `Heap` of `<Memory>`, `Data_Size` of the buffers and blackboards, the stacks (`Stacks`, or 8 KiB for each process), the memory blocks of the type `DATA`, and the volumes, all together | the RAM that the board has behind the kernel: 1008 MiB on both boards |
| The image of a partition, with its variables | `Bytes` of its `<Memory>` |
| The kernel itself: its image with those of all partitions, 8 KiB of stack for each process, the messages of the ports, the page tables, 4 KiB for the console of each partition, and the tables of the volumes: about 150 bytes for each of the `MaxNbFile`, and 4 for each block | 15 MiB, which are in front of the memory of the partitions on both boards |
| `<Host>` | 256; a name has up to 255 letters, digits, points and hyphens; see "Hosts and sockets" |
| `<Receive>` and `<Join>` of `<Sockets>` | 32 each, only in a POSIX partition; the limits of a message are those of a port |
| `<Send>` of `<Sockets>` | 256, only in a POSIX partition |
| `<Volume>` | 256, used only by POSIX partitions; 1 to 256 files and directories in each (`MaxNbFile`), and a `Size` in blocks of 1 KiB; see "Volumes and files" |
| `<Memory_Block>` | the addresses from 0x80000000 to 0xffffffff, from a multiple of 4096 on (see "Memory blocks") |

A partition has one of two environments, the attribute `Environment` of its
`<Definition>`:

- `ARINC653`, also without the attribute: `main()` runs in the main process,
  before the mode `NORMAL`, and creates the processes, the ports and the error
  handler there. After that, these services return `INVALID_MODE`.
- `POSIX`: `main()` runs in a thread, in the mode `NORMAL`, with the priority
  119. It creates other threads with `pthread_create()` (`<pthread.h>`), whose
  priorities are from 1 to 238. The services of ARINC 653 that create processes,
  ports and the error handler work, too, but not those that create buffers,
  blackboards, semaphores, events and mutexes. When `main()` returns, the
  buffered output is written and the partition goes idle, with all its threads.

`<Threads>` has the number of processes and threads that the partition creates
in all, without the one that runs `main()`: one that has ended keeps its place.
An ARINC 653 partition can't use `pthread_create()`: the linker says that
`posix_config_threads` is undefined.

A thread with the policy `SCHED_RR` lets the others of its priority run after a
time slice of 1 ms, or as long as `TimeSlice` of `<Threads>` says. Only the time
in which the thread runs counts: if a thread of a higher priority or another
partition interrupts it, it gets the rest of its time slice afterwards. So a
time slice may be longer than the window of the partition (`Duration` of
`<Slot>`): then the threads take turns only after several windows.

The threads share data with mutexes (`pthread_mutex_...()`), wait for a change
of them at condition variables (`pthread_cond_...()`), and use semaphores
(`<semaphore.h>`). `<Named_Semaphores>` lists the names of the semaphores that
`sem_open()` may create; it refuses every other one with `EACCES`. The
semaphores of a partition are its own: if two partitions open the same name,
they have two semaphores.

They send messages to each other with message queues (`<mqueue.h>`): a message
with a higher priority comes first. `<Message_Queues>` lists the names of those
that `mq_open()` may create, how many messages each one can hold, and how long
these can be. Every other name gets `EACCES`, and attributes that ask for more
`ENOSPC`. The memory for the messages is a part of `Bytes` of `<Memory>`:
`MaxMessageSize` and 24 bytes for each of `MaxNbMessage` messages.
`mq_notify()` tells the partition with a signal when a message comes to an empty
queue, or lets a thread call a function; this thread counts in `<Threads>`.
`mq_unlink()` removes a message queue, and after the last `mq_close()`,
`mq_open()` can create it again.

A thread can also have values of its own, each for a key that all threads know
(`pthread_key_create()`, `pthread_setspecific()`, `pthread_getspecific()`).
`Keys` of `<Threads>` says how many keys a partition can create; without it,
there are none, and `pthread_key_create()` gives `EAGAIN`. The values need 8
bytes for each key in each process of the partition.

A thread can send a signal with a value to its own partition (`sigqueue()` with
the ID of `getpid()`, the `Identifier` of the partition plus 1). The threads
usually block it (`pthread_sigmask()`), and one of them waits for it
(`sigwait()`). Up to 32 signals can wait until a thread takes them. A signal that
nobody waits for and that a thread doesn't block does what the standard says:
most of them end the partition, with the application error `Signal <number>` for
the health monitor.

`<Timers>` says how many timers a partition can create with `timer_create()`.
When a timer expires, it sends a signal, or lets a thread call a function
(`SIGEV_THREAD`); this thread counts in `<Threads>`. With this element, also
with `Count="0"`, the partition can use `alarm()`, and the library has a thread
of its own that waits for the timers, with the priority 239. This thread doesn't
count in `<Threads>`, but needs 8 KiB of `Stacks`. Without the element, there is
neither, and the linker says that `posix_config_alarm` is undefined if the
partition calls `alarm()`. `nanosleep()` and `clock_nanosleep()` need no timers.

All partitions share the calendar time, the clock `CLOCK_REALTIME`. Only a
partition whose `<Definition>` has `SetCalendarTime="true"` may set it with
`clock_settime()`, whichever its environment is; the others get `EPERM`. All
partitions then have the new time, and a thread that waits for a time of this
clock goes on when the clock shows it. The system time (`CLOCK_MONOTONIC`,
`GET_TIME`), the windows, the time-outs and the timers don't change. The clock
of the board keeps its time, so the old one is back after a reset of the module.

The stack on which `main()` runs has 8 KiB, or what `MainStack` of `<Memory>`
says. `Stacks` is the memory for all stacks of a partition: that of `main()`,
those of the processes (`STACK_SIZE` in `CREATE_PROCESS()`), those of the
threads (8 KiB, if the application doesn't give another size with
`pthread_attr_setstacksize()` or the memory with `pthread_attr_setstack()`),
that of the error handler and, in a POSIX partition, 8 KiB on which it starts,
and 8 KiB for the thread of the timers if there are some. Without `Stacks`,
there are 8 KiB for the error handler and for each place of `<Threads>`.

    <Definition Name="P1" Environment="POSIX"/>
    <Memory Bytes="300K" MainStack="16K" Stacks="256K"/>
    <Threads Count="20" TimeSlice="2ms" Keys="4"/>
    <Named_Semaphores>
        <Semaphore Name="/ready"/>
    </Named_Semaphores>
    <Message_Queues>
        <Message_Queue Name="/commands" MaxMessageSize="64" MaxNbMessage="8"/>
    </Message_Queues>
    <Timers Count="2"/>

For a new example, test, benchmark or configuration, a directory with such a
Makefile is enough: `make` finds it. A new library also has to be in the lists
of `misc/make/config.mk`, in the order in which the images are linked. A board
describes itself in the file `bsp.mk` of its directory in `jetos/bsps`: its
architecture and how QEMU runs it.

`make` works in every directory that has a Makefile, and builds only that,
after the libraries that its images are linked with. `make run` runs a project
in QEMU; `make run-gdb` and `make debug-gdb` debug it (see "Debugging").

### The machine code

`misc/scripts/check_image/elfcheck.py` checks the machine code of every image
after its link. The build stops unless

- the image has one segment with the sections of its linker script, and no
  undefined symbol;
- the kernel fits in front of the memory of the partitions, with everything that
  it takes from its heap when it starts: `deployment.c` has worked out how much
  this is for the configuration (`jet_kernel_memory`);
- every file that is linked into it is of the source tree, and all its code
  was compiled by clang 23.1.8 from the sources of the tree as they are: the
  debug information names them, with a checksum of each C file and header;
- every byte of the code belongs to a function, or to an object among the
  code, or fills the space between two of them;
- the code is the one that the options ask for:

| What the code doesn't have | Options |
|---|---|
| An instruction that the processor doesn't have, or that only protects branches | `-march=`, `-mcpu=`, `-fcf-protection=none`, `-mbranch-protection=none` |
| A product and a sum joined into one operation | `-ffp-contract=off` |
| A choice between two numbers that are both computed (`c ? a : b` with constant expressions, see above) | |
| In the kernel and the hypervisor: a floating-point register, except where the kernel saves and restores those of the partitions | `-mgeneral-regs-only` |
| In C: a function without a frame, a jump to another function, a jump to an address that is computed, data among the instructions | `-fno-omit-frame-pointer`, `-fno-optimize-sibling-calls`, `-fno-jump-tables` |
| An instruction without a line of the source, except those that only move a value between the registers and the frame or go on to the next part of the function (not checked with `SANITIZE=1` and `COVERAGE=1`, whose checks and counters have no line) | `-g` |

The exceptions are listed in that file. The linker itself reports sections for
exceptions (`.eh_frame`), for the addresses of objects (`.got`) and for notes,
since the linker scripts don't name them.

For the review of the machine code against its source, each image has a report
next to it (`pok.elf.objcode`, ...). It has

- how many instructions have no line of the source, by their names;
- every call that the compiler added to those of the source, with its line:
  `memcpy()` and `memset()`, which copy and clear objects, and on arm64 the
  functions that compute a `long double`;
- the functions that are in the image but that nothing leads to: no function
  that is reached from the start of the image, and no data, has a call or the
  address of them.

`make objlist` writes the machine code of the images under each line of their
source, with what the compiler added marked (`pok.elf.lst`, ...). It takes the
images that are built for the board under `jetos/examples/`, or under the
directory in `LIST`:

    make objlist
    make objlist LIST=jetos/examples/mutex  # only the images of one project
    make BSP=arm64-qemu objlist LIST=tests/libm

`misc/scripts/check_image/elfcheck.py` also checks an image by hand; with
`--help`, it shows how.

The images don't depend on the place of the source tree or on the time of the
build: the same sources give the same files. The debug information changes no
code and no data: without it, only the place of the table of sections would
differ in the ELF header, which the x86_64 kernel and the hypervisor load with
their code.

### The stacks

`make stack-report` works out how much of its stacks each image needs in the
worst case, and compares it with their sizes. It takes the images that are
built for the board under `jetos/examples/`, or under the directory in `LIST`:

    make stack-report
    make stack-report LIST=tests
    make BSP=arm64-qemu stack-report LIST=jetos/examples/mutex

The result, in bytes, for all images together (here those of `tests/`):

    The kernel (7 images)
          size    needed      left
         16384      1304     15080  the boot
          8176      2944      5232  the idle state of a paused partition
          8176      3624      4552  a partition, the monitor, the GDB server
          8176      3896      4280  a process

    The hypervisor (5 images)
          size    needed      left
         16384      2704     13680  CPU 0
         16384      2608     13776  another CPU
            64         4        60  another CPU until it is in 64-bit mode

    The partitions (12 images)
          size    needed      left
          8192      5512      2680  the main process: tests/libm/P1
                    3624            a process, if it starts in error_handler(): tests/libc/P2

Of several stacks for the same use, the one with the fewest bytes left is shown.
A stack that is too small, or whose need has no bound, is an error. The size of
the stack of a process is that of `STACK_SIZE` in `CREATE_PROCESS()`, which the
report doesn't know: it gives the need for each function that a process may
start in. The same goes for the threads of a POSIX partition: the report finds
their functions in the calls of `pthread_create()`, so each call has to name its
function itself, and that of the fault handler in those of
`FACE_HMFM_Create_Fault_Handler()`. A signal needs its bytes on top of those of
the thread that it interrupts: the report has a line for that, with the deepest
of the functions that can handle one. A signal that interrupts such a function
needs the same again.

`misc/scripts/stack_usage/stack_usage.py` reads the machine code of the image,
not the source:

- It follows the stack pointer through every path of every function, also of
  the routines in assembly, so it knows how deep the stack is at each call.
- It follows the calls. For a call through a pointer, it finds the functions
  that the callers give as an argument (`qsort()`, the system calls), or those
  that a table holds (the operations of a partition, the consoles of a board).
  If it can't find them in the kernel, the hypervisor or the libraries, this is
  an error: the table `POINTERS` in `calls.py`, next to the script, needs an
  entry. In the other code of a partition, it takes every function whose address
  is taken; the calls between the components of syspart are listed as not
  counted.
- It adds the interrupts. An interrupt of the kernel uses the stack of the code
  that it interrupts, and at most two are on top of each other: the handler of
  the first one may call the scheduler of the partition with the interrupts on,
  that of the second one doesn't (`preempt_local_disabled`).
- A function that leads back to itself is an error. In the kernel, the
  scheduler, the deadlines and the error handling call each other, but the
  state of the partition rules out every way back; the class `Kernel` in
  `ways.py`, next to the script, has these facts, for a review of them.

An exception in the kernel itself isn't counted, since it stops the system, and
neither is a stop of GDB in the kernel.

The report of an image is next to it (`pok.elf.stack`, ...). It has the deepest
way on each stack, with the bytes that are used at each call; the functions that
each call through a pointer may lead to; and for every function the bytes that
it uses itself and those with all functions that it calls. In the kernel of
`SANITIZE=1` and `COVERAGE=1`, whose functions use much more, the stacks have
32 KB instead of 8.

## The libraries and POSIX.1-2024

The partitions are linked with the libraries of `jetos/libs`. The C library
`libc` and the mathematical library `libm` follow POSIX.1-2024 (IEEE Std
1003.1-2024, The Open Group Base Specifications Issue 8, aligned with
C17) as a subprofile: the interfaces that need no service of the
operating system beyond the syscalls of JetOS. `<unistd.h>` says so with
`_POSIX_VERSION` (`202405L`) and `_POSIX_SUBPROFILE` (1). A process of
the standard is a partition, and a thread a process of the partition. The
headers of the profile:

| Header | Contents |
|--------|----------|
| `<arpa/inet.h>`, `<netdb.h>`, `<netinet/in.h>`, `<sys/socket.h>` | `htonl()`, `htons()`, `ntohl()`, `ntohs()`, `inet_ntop()` and `inet_pton()` for addresses of IPv4, and in a POSIX partition `getaddrinfo()`, `freeaddrinfo()` and `getnameinfo()` for the names of hosts (see "Hosts and sockets") |
| `<sys/socket.h>`, `<devctl.h>`, `<sys/ioctl.h>` | in a POSIX partition: sockets for messages between partitions: `socket()`, `bind()`, `connect()`, `getsockname()`, `getpeername()`, `getsockopt()`, `setsockopt()`, `send()`, `sendto()`, `recv()`, `recvfrom()`, and `posix_devctl()` with `FIONBIO` and `SOCKCLOSE` (see "Hosts and sockets") |
| `<sys/select.h>`, `<sys/time.h>` | in a POSIX partition: `select()`, a wait until one of several sockets is ready, with `FD_ZERO()`, `FD_SET()`, `FD_CLR()` and `FD_ISSET()` for its sets of descriptors (see "Hosts and sockets") |
| `<assert.h>` | `assert()`, which writes its message to `stderr` and calls `abort()`, and `static_assert` |
| `<ctype.h>` | the classes and the case mappings of the characters of the C locale |
| `<dirent.h>` | the names in the directories of a POSIX partition: `opendir()`, `readdir()`, `readdir_r()`, `rewinddir()` and `closedir()` (see "Volumes and files") |
| `<errno.h>` | `errno`, one for each process, and the error numbers (`jetos/libs/include/posix`, shared with the kernel) |
| `<fcntl.h>` | in a POSIX partition: `open()` and `creat()` for files (see "Volumes and files"), and their flags, of which some are also for `sem_open()`, `shm_open()` and `mq_open()` |
| `<fenv.h>` | the floating-point environment: the exception flags and the rounding direction |
| `<float.h>` | the characteristics of the floating-point types (`jetos/libs/include/posix`) |
| `<inttypes.h>` | the `PRI*` and `SCN*` macros, `imaxabs()`, `imaxdiv()`, `strtoimax()`, `strtoumax()` |
| `<iso646.h>`, `<stdalign.h>`, `<stdbool.h>`, `<stdnoreturn.h>` | names for operators, `alignas` and `alignof`, `bool`, `noreturn` (`jetos/libs/include/posix`) |
| `<limits.h>` | the limits of the integer types and of the interfaces (`DELAYTIMER_MAX`, `HOST_NAME_MAX`, `MQ_PRIO_MAX`, `NAME_MAX`, `NL_ARGMAX`, `NSIG_MAX`, `OPEN_MAX`, `PAGESIZE`, `PATH_MAX`, `PTHREAD_DESTRUCTOR_ITERATIONS`, `PTHREAD_STACK_MIN`, `RTSIG_MAX`, `SEM_VALUE_MAX`, `SIGQUEUE_MAX`, `SSIZE_MAX`, `STREAM_MAX`, `TZNAME_MAX`, ...) |
| `<locale.h>` | `setlocale()` and `localeconv()`: the C (POSIX) locale only |
| `<math.h>` | every real function in `float`, `double` and `long double`, the classification and comparison macros, and the Bessel functions, `signgam` and the `M_*` constants of XSI |
| `<mqueue.h>` | the message queues of a POSIX partition: `mq_open()`, `mq_send()`, `mq_timedsend()`, `mq_receive()`, `mq_timedreceive()`, `mq_getattr()`, `mq_setattr()`, `mq_notify()`, `mq_close()` and `mq_unlink()` |
| `<pthread.h>`, `<sched.h>` | the threads of a POSIX partition: `pthread_create()`, `pthread_self()`, `pthread_equal()`, `pthread_once()`, `pthread_getcpuclockid()`, their attributes (`pthread_attr_...()`), and their scheduling (`pthread_getschedparam()`, `pthread_setschedparam()`, `pthread_setschedprio()`, `sched_yield()`, ...), with the policies `SCHED_FIFO`, `SCHED_RR`, and `SCHED_OTHER`, which works as `SCHED_FIFO`; their mutexes (`pthread_mutex_init()`, `pthread_mutex_lock()`, `pthread_mutex_trylock()`, `pthread_mutex_timedlock()`, `pthread_mutex_unlock()`) with attributes (`pthread_mutexattr_...()`), also with a priority ceiling (`pthread_mutex_getprioceiling()`, `pthread_mutex_setprioceiling()`); their condition variables (`pthread_cond_init()`, `pthread_cond_wait()`, `pthread_cond_timedwait()`, `pthread_cond_signal()`, `pthread_cond_broadcast()`, `pthread_cond_destroy()`) with attributes (`pthread_condattr_...()`); and the values that each thread has for itself (`pthread_key_create()`, `pthread_setspecific()`, `pthread_getspecific()`) |
| `<semaphore.h>` | the semaphores of a POSIX partition: `sem_init()`, `sem_destroy()`, `sem_open()`, `sem_close()`, `sem_unlink()`, `sem_wait()`, `sem_trywait()`, `sem_timedwait()`, `sem_clockwait()`, `sem_post()` and `sem_getvalue()` |
| `<setjmp.h>` | `setjmp()` and `longjmp()` |
| `<signal.h>` | the signals of a POSIX partition: `sigqueue()`, `sigaction()` for functions that handle them, the functions that wait for one (`sigsuspend()`, `sigwait()`, `sigwaitinfo()`, `sigtimedwait()`), `pthread_sigmask()`, `sigpending()`, and sets of signals (`sigemptyset()`, `sigaddset()`, ...) |
| `<stdarg.h>`, `<stddef.h>`, `<stdint.h>` | the arguments of variadic functions, the common types and macros, the integer types of given sizes, their limits and constants (`jetos/libs/include/posix`, shared with the kernel and the hypervisor) |
| `<stdio.h>` | formatted output to the streams and to strings, formatted input from strings, and the streams `stdout` and `stderr`, which are the console of the partition at the start, and `stdin`, which has no input; in a POSIX partition also the streams for files: `fopen()`, `freopen()`, `fclose()`, `fread()`, `fgetc()`, `fgets()`, `fseek()`, `fseeko()`, `ftell()`, `ftello()` and `fileno()`, and `remove()` and `rename()` (see "Volumes and files") |
| `<stdlib.h>` | the numeric conversions, integer arithmetic, searching and sorting, pseudo-random numbers (with `rand_r()`, see below), the allocation of memory on the heap of the partition, `abort()` |
| `<string.h>`, `<strings.h>` | the string and memory functions, with the extensions of POSIX (`strdup()`, `strtok_r()`, `strerror_r()`, `stpcpy()`, ...) |
| `<sys/mman.h>` | the shared memory objects of a POSIX partition: `shm_open()` and `mmap()` (see "Memory blocks") |
| `<sys/stat.h>` | in a POSIX partition: `stat()` and `fstat()`, which tell about a file or a shared memory object, `mkdir()` and `umask()`, and the types and permissions of files |
| `<sys/types.h>`, `<unistd.h>` | the types `clock_t`, `clockid_t`, `dev_t`, `gid_t`, `ino_t`, `mode_t`, `nlink_t`, `off_t`, `pid_t`, `pthread_attr_t`, `pthread_cond_t`, `pthread_condattr_t`, `pthread_key_t`, `pthread_mutex_t`, `pthread_mutexattr_t`, `pthread_once_t`, `pthread_t`, `size_t`, `ssize_t`, `time_t`, `timer_t`, `uid_t` (`jetos/libs/include/posix`, shared with the kernel), the macros of the profile, `alarm()`, `gethostname()`, `getpid()` and `pause()`, and in a POSIX partition the functions for files: `access()`, `chdir()`, `close()`, `fsync()`, `ftruncate()`, `getcwd()`, `link()`, `lseek()`, `read()`, `rmdir()`, `unlink()` and `write()` (see "Volumes and files") |
| `<tgmath.h>` | the type-generic macros of the real functions, which choose their function by the sizes of their arguments |
| `<time.h>` | the clocks `CLOCK_REALTIME` and `CLOCK_MONOTONIC`, the clocks of the processor time of the partition (`CLOCK_PROCESS_CPUTIME_ID`, `clock()`) and of each thread (`pthread_getcpuclockid()`), `clock_settime()` for the partitions that may use it, the calendar time in UTC (with `asctime_r()` and `ctime_r()`, see below), `strftime()`, and in a POSIX partition `nanosleep()`, `clock_nanosleep()` and the timers: `timer_create()`, `timer_delete()`, `timer_settime()`, `timer_gettime()` and `timer_getoverrun()` |

All code, that of the kernel and the hypervisor too, is built with
`-nostdinc`: no header of the compiler or of the system is used. The
profile has no processes, wide characters, complex numbers or environment, and
of the threads, signals and streams only what the table says. The code of the
partitions is compiled with `__STDC_NO_COMPLEX__` and `__STDC_NO_THREADS__` (no
`<threads.h>`) defined (`LIBS_CFLAGS` and `PARTITION_CFLAGS` in the top-level
`Makefile`).

- `long double` is the 80-bit format of the x87 on x86_64 and binary128 on
  arm64, which has no instruction for it: `jetos/libs/libm/arm64/softfloat`
  adds, subtracts, multiplies, divides, compares and converts it in
  software, in the current rounding direction and with the exceptions, so
  `libm` needs no function of a compiler's run-time library. It is ported
  from Berkeley SoftFloat 3e, by John R. Hauser,
  under its 3-clause BSD licence (in the header of each file). The
  compiler calls the comparisons through `jetos/libs/libm/arm64/tf.c`.
- Every function may be called from several processes of a partition
  at the same time, except `asctime()`, `ctime()`, `gmtime()`,
  `localtime()`, `localeconv()`, `rand()`, `srand()`, `setlocale()`,
  `strerror()` and `strtok()`, which keep static data (the `_r`
  variants don't). The functions for a stream hold its lock, and the
  allocation functions that of the heap, for the whole call.
- With `_POSIX_C_SOURCE` defined as `202405L` before the first header, a
  header makes visible only its names in the standard and names
  reserved for the implementation (its include guard is one,
  `_LIBJET_<NAME>_H`); `_XOPEN_SOURCE` defined as 800, or no such macro,
  adds the XSI names of `<math.h>`. The configuration header
  `jetos/libs/include/config.h`, which the build includes in every file of a
  partition, and the APEX interface (`libarinc653`) are extensions.
- `asctime_r()`, `ctime_r()` and `rand_r()` are functions of the edition of 2008
  that POSIX.1-2024 has removed; the FACE Technical Standard, which refers to
  that edition, requires them (`rand_r()` for the profile Security, the others
  for Safety Base). They are declared unless the application asks for the
  edition of 2024 (`_POSIX_C_SOURCE` from `202405L` or `_XOPEN_SOURCE` from 800
  on): then their names are free for the application.
- The standard guarantees an application 64 threads
  (`_POSIX_THREAD_THREADS_MAX`). A POSIX partition can create as many as its
  configuration says (`<Threads>`), so an application that relies on the 64
  needs them there, and `PTHREAD_THREADS_MAX` isn't defined. The memory of the
  partition decides how many semaphores without a name it has, so
  `SEM_NSEMS_MAX` isn't defined either.
- A mutex reports the mistakes of its users, as the type
  `PTHREAD_MUTEX_ERRORCHECK` of the standard does: `EDEADLK` if its owner locks
  it again, `EPERM` if another thread unlocks it. The thread that unlocks a
  mutex or a semaphore gives it to the waiting thread with the highest priority,
  so that no other one can take it in between.
- A mutex with the protocol `PTHREAD_PRIO_PROTECT` has a priority ceiling, and
  its owner runs at least with this priority. `PTHREAD_PRIO_INHERIT` gives
  `ENOTSUP`, as the profiles of the FACE Technical Standard don't have it. Only
  a thread of POSIX can lock a mutex with a ceiling: a process that
  `CREATE_PROCESS()` has created, and the error handler, get `EINVAL`. So does a
  thread whose own priority is higher than the ceiling, also from
  `pthread_mutex_setprioceiling()`.
- A wait at a condition variable ends with 0 when a function has handled a
  signal in the thread: the standard allows it, and the thread would miss it if
  another one woke it while the function runs. So a thread has to look again
  after each wait whether it still has to wait, as the standard wants it
  anyway. `pthread_cond_wait()` checks its mutex: `EPERM` if the thread doesn't
  own it. If the thread can't lock it again after the wait, since its priority
  is higher than the ceiling by then, it gets the error of
  `pthread_mutex_lock()` and doesn't own the mutex.
- The configuration decides how many keys there are for the values of the
  threads (`Keys` of `<Threads>`), not the 128 of the standard
  (`_POSIX_THREAD_KEYS_MAX`), so `PTHREAD_KEYS_MAX` isn't defined. A number that
  is no key gives `EINVAL`, or NULL. The destructors run when the function of a
  thread returns, but not at the end of `main()`, which ends the partition, nor
  for a process that `CREATE_PROCESS()` has created.
- `sem_init()` gives `ENOTSUP` for a semaphore that is shared between processes,
  that is partitions: the library of a partition knows only its own threads.
- There is memory for one semaphore of each name in the configuration
  (`<Named_Semaphores>`). `sem_unlink()` removes it, but as long as it is still
  open, `sem_open()` can't create a new one with this name (`ENOMEM`).
- A message queue belongs to one partition, as the FACE Technical Standard wants
  it. The standard has a new thread for each call of a function of
  `mq_notify()`. Here, each message queue has one for all its calls, which can't
  get another stack later (`EAGAIN`). Until a thread has got the signal of a
  queue, or the call has begun, `mq_notify()` gives `EBUSY` for this queue: so
  each registration leads to one signal or call. `mq_close()` ends the waits of
  the threads that wait with the descriptor (`EBADF`), which the standard leaves
  open.
- There is memory for one message queue of each name in the configuration
  (`<Message_Queues>`). `mq_unlink()` removes it, but as long as it is still
  open, `mq_open()` can't create a new one with this name (`ENOSPC`).
- A signal can only be sent to the own partition: for every other process,
  `sigqueue()` gives `ESRCH`. Of several threads that wait for a signal, the one
  with the highest priority gets it. The values of the signals are also kept if
  the application hasn't asked for it. `sigtimedwait()` without a time-out waits
  without a limit. A signal that stops a process sets the partition to the mode
  `IDLE` for good, as nobody could let it go on.
- A function that handles a signal (`sigaction()`) runs in the calling thread if
  this doesn't block the signal, or else in the thread with the highest priority
  that doesn't. It may use the whole library, also `malloc()` and `printf()`:
  a signal never interrupts a thread in a critical section of the library. A
  thread that waits in a service of ARINC 653 handles the signal when the
  service returns, and a process that `CREATE_PROCESS()` has created gets none.
- `SIGFPE`, `SIGILL`, `SIGSEGV` and `SIGBUS` come for the mistakes of a thread
  only if a function handles them. Without one, and for a mistake in a critical
  section of the library, the health monitor gets the error, as in a partition
  of ARINC 653. arm64 has no exception for a division by zero.
- A function that handles a signal uses the stack of the thread that the signal
  interrupts: about 1.6 KB, and what the function itself needs, for each signal
  that is handled at the same time. A signal in `sa_mask` has to wait.
- A function that handles a signal ends `nanosleep()` and `clock_nanosleep()` of
  its thread, also with the flag `SA_RESTART`. Intervals and timers follow
  `CLOCK_MONOTONIC`, so a new calendar time doesn't change them.
- `clock_settime()` takes times up to the year 2242 (8589934592 seconds since
  the Epoch): the nanoseconds of the clock have to fit in 64 bits.
- `timer_settime()` gives `EINVAL` for an absolute time of a timer that uses
  `CLOCK_REALTIME`. The standard allows it, but the FACE Technical Standard
  (3.2, 4.1.1.3) doesn't: another partition can set this clock. A period of less
  than 100 µs is rounded up to that. The configuration decides how many timers
  there are, not the 32 of the standard (`_POSIX_TIMER_MAX`), so `TIMER_MAX`
  isn't defined.
- A timer with `SIGEV_THREAD` has one thread for all its expirations, not a new
  one for each. It calls the function once for each expiration, one after the
  other, each time with the environment of a new thread, and the values that the
  function sets for keys go to their destructors when it returns. When the timer
  is deleted, the thread waits for the next timer that needs the same stack.
- `mmap()` supports only shared mappings (`MAP_SHARED`) of shared memory objects
  at an address that the kernel chooses, and no code; everything else gives
  `ENOTSUP`. `ftruncate()` gives `EBUSY` if an object would become smaller while
  a partition has it mapped: the standard would take the memory away from the
  partitions. The memory of an object that becomes smaller and then larger again
  has the same contents as before.
- All partitions are the same user, 0, so of the permissions of an object only
  those of the user count (`S_IRUSR`, `S_IWUSR`).
- A partition can have 32 descriptors (`OPEN_MAX`), of which 0, 1 and 2 are the
  standard streams; the others are for files, directories, shared memory
  objects, sockets and message queues, so `MQ_OPEN_MAX` isn't defined.
  `mq_close()` closes that of a message queue, and `close()` all others, also
  `posix_devctl()` that of a socket. The library has no function that ends a
  mapping or removes a shared memory object: the two FACE profiles don't require
  one.
- `stat()` and `access()` also find a shared memory object, as a file in the
  root directory; the other functions for files don't. The standard leaves that
  open.
- The addresses for sockets are those of IPv4 (`AF_INET`): the FACE Technical
  Standard leaves the choice between IPv4 and IPv6 to the operating system.
- `getaddrinfo()` knows the hosts of the configuration, and sends nothing to
  find one. Its result is always one address for messages (`SOCK_DGRAM`,
  `IPPROTO_UDP`). A service has no name, it is a port. Without `<Hosts>`, and
  for a partition that is no host, `gethostname()` gives the name of the
  partition.
- `<unistd.h>` defines the options `_POSIX_THREAD_PRIORITY_SCHEDULING`, the
  scheduling of threads, `_POSIX_THREAD_PRIO_PROTECT`, the mutexes with a
  priority ceiling, `_POSIX_THREAD_ATTR_STACKADDR` and
  `_POSIX_THREAD_ATTR_STACKSIZE`, the stacks of threads, `_POSIX_SEMAPHORES`,
  `_POSIX_REALTIME_SIGNALS`, `_POSIX_TIMERS`, `_POSIX_CLOCK_SELECTION`,
  `_POSIX_MESSAGE_PASSING` and `_POSIX_FSYNC`, but no other one for threads
  (`_POSIX_THREADS`, `_POSIX_TIMEOUTS`, ...), and neither
  `_POSIX_SHARED_MEMORY_OBJECTS` nor `_POSIX_SYNCHRONIZED_IO`, since the profile
  doesn't have all functions of these options.
- A function reports an error in `errno`; the mathematical functions
  raise the floating-point exceptions (`math_errhandling` is
  `MATH_ERREXCEPT`). The accuracy of each mathematical function, which
  the standard leaves to the implementation, is a bound in ulp stated by
  its high level requirements.

`build/docs/Libc_SRQs.pdf` and `Libm_SRQs.pdf` require the profile and the
choices that the standard leaves to the implementation (see "System
requirements"), and the tests `tests/libc` and `tests/libm` check it (see
"Testing").

## Memory blocks

A memory block is memory that the configuration of a module gives to one or
more partitions in addition to their own (`tests/memblocks`,
`jetos/examples/memblocks`):

    <Memory_Block Name="Shared_RAM" VirtualAddress="0xe0000000"
        PhysicalAddress="0" Size="0x2000" />
    <Memory_Block Name="Device" VirtualAddress="0xe1000000"
        PhysicalAddress="0xfed00000" Size="0x1000" Type="IO" />

`VirtualAddress` is its address in the partitions, from 0x80000000 to
0xffffffff. Each partition that uses the block names it in its own
configuration, with its access:

    <Memory_Block NameRef="Device" UserAccess="READ_ONLY"/>

`GET_MEMORY_BLOCK_STATUS()` tells a partition the address, the size and its
access. The code in a block can't be executed. There are two types:

- `DATA` (the default): RAM. The kernel takes it from the RAM after the
  partitions and clears it; `PhysicalAddress` isn't used.
- `IO`: the memory of a device (its registers, or for example the picture
  memory of a graphics card) at `PhysicalAddress`, which is a multiple of the
  page size (4 KiB) and below 4 GiB. The kernel maps it without caching it and
  doesn't write to it. It stops at start-up if a part of the block is in the
  RAM. It doesn't know the devices: the configuration must not give a partition
  a device that the kernel uses itself, such as the interrupt controller and the
  serial ports of arm64.

In a POSIX partition, each block of the type `DATA`, also without the attribute
`Type`, can be a shared memory object. Its name is that of the block with a
slash before it, and capital and small letters are different:

    int fd = shm_open("/Shared_RAM", O_CREAT | O_RDWR, S_IRUSR | S_IWUSR);

    ftruncate(fd, 5000);
    p = mmap(NULL, 5000, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);

The first `shm_open()` with `O_CREAT` creates the object, with the size 0 and
with zeros in its memory. It exists until the module stops, also if a partition
starts again. Only a partition with `READ_WRITE` access can create it, set its
size, up to that of the block, and open it with `O_RDWR`; for the others, that
gives `EACCES`. All partitions see the same size (`stat()`). The memory is
mapped from the start of the module, and the page tables never change: `mmap()`
only tells the address. For `PROT_WRITE` it is that of the block. For
`PROT_READ`, a partition that may write to the block gets another one, 8 GiB
behind it, where it can only read. An ARINC 653 partition doesn't see the
object, but the whole block (`tests/sharedmem`).

`jetos/examples/syspart-graphic` draws into the memory of a graphics card with
two such blocks. It needs `-vga std` instead of `-vga none` (see its `README`).

## Hosts and sockets

For the sockets of POSIX, a partition has a name and an address of IPv4. The
`config.xml` of the project lists them (`tests/sockets`):

    <Hosts>
        <Host Name="nav" Address="10.0.0.1" PartitionNameRef="P1"/>
        <Host Name="display" Address="10.0.0.2" PartitionNameRef="P2"/>
        <Host Name="all-displays" Address="239.1.1.1"/>
    </Hosts>

A host without a partition is a multicast group, whose address is from 224.0.0.0
to 239.255.255.255. Each name, each address and each partition is in only one
host, and capital and small letters of a name are the same. The address of a
partition can't begin with 0 or 127. All POSIX partitions know all hosts
(`getaddrinfo()`, `getnameinfo()`), also one that is none itself.

What a partition may do with sockets is in its own `config.xml`. Everything else
is refused:

    <Sockets>
        <Receive Port="5000" MaxMessageSize="256" MaxNbMessage="8"/>
        <Join HostNameRef="all-displays"/>
        <Send HostNameRef="display" Port="6000"/>
    </Sockets>

- `<Receive>`: the partition receives messages at this port. The kernel has the
  memory for them from the start, so no partition can use up that of another.
- `<Join>`: the partition may join this multicast group. Then its ports also get
  the messages to the group.
- `<Send>`: the partition may send to this port of a host, a partition or a
  group. The build stops if no partition receives messages there, and if the
  members of a group have different values of `MaxMessageSize`. A partition may
  always send to its own ports, at its address or at 127.0.0.1.

There is no network: the kernel (`jetos/kernel/core/socket.c`) copies each
message into the port that gets it, as a whole and behind those that are there.
Its receiver gets the address of the sender from the kernel, so it can rely on
it. If nobody has opened the port, the message is lost, as on a network. A
message to a group is lost only for the members that have no room. When a
partition starts again or becomes idle, its ports are closed and empty.

The functions of `<sys/socket.h>` follow the standard and FACE. What is special:

- A thread that sends to a full port waits until it has room, and one that
  receives waits for a message. So a partition that receives nothing holds up
  those that send to it. A partition that mustn't be held up sets `FIONBIO` with
  `posix_devctl()`, or `SOCK_NONBLOCK`: then the functions fail with `EAGAIN`.
- `posix_devctl()` with `SOCKCLOSE` closes a socket. Functions that wait for it
  fail with `EBADF`.
- A port is in one socket only, also with `SO_REUSEADDR`. `bind()` with the port
  0, and `connect()` for a socket without a port, take the first `<Receive>`
  that is free: a program that needs a certain port calls `bind()` for it first.
- A socket without a port can send, but nobody can answer, and `recv()` fails
  with `EINVAL`.
- `SO_RCVBUF` limits how many bytes wait in the port, within its configuration.
  `SO_SNDBUF` is the longest message that the socket sends. `IP_MULTICAST_TTL`
  with 0 keeps a message in the partition. `IP_TTL` has no effect.
- A port can join a multicast group after `bind()`, not before.
- A message that is longer than the buffer of `recv()` loses its end, as the
  standard says. A buffer with the `MaxMessageSize` of the port is long enough.
- `select()` waits until one of several sockets is ready: for reading, if
  `recv()` wouldn't wait, and for writing, if `send()` wouldn't with a message
  of one byte. So a socket without a peer is always ready for writing, whatever
  `sendto()` does. None has an exceptional condition. If another thread closes a
  socket or gives it another peer, `select()` looks again. After a signal whose
  action has the flag `SA_RESTART`, it goes on waiting until the same time.
- The standard streams, files and shared memory objects are always ready for
  `select()`, as no function waits for them. A file also has an exceptional
  condition then: the standard wants it. A message queue gives `EBADF`.

## Volumes and files

A volume is a part of the RAM that has files and directories. Several POSIX
partitions can use the same one. The `config.xml` of the project lists them
(`tests/files`):

    <Volumes>
        <Volume Name="routes" Size="256K" MaxNbFile="32"/>
    </Volumes>

- `Name` has letters, digits, points, hyphens and underscores. Two volumes can't
  have names that differ only in capital and small letters.
- `Size` is the room for the contents of the files, in blocks of 1 KiB. Each
  block belongs to one file.
- `MaxNbFile` is how many files and directories there can be together, and how
  many names: a file with two names needs two of them.

Each partition that uses a volume names it in its own `config.xml`:

    <Volumes>
        <Volume NameRef="routes" Alias="maps" UserAccess="READ_ONLY"/>
    </Volumes>

`Alias` is the name that the volume has in this partition; without it, it is
that of the project. `UserAccess` is `READ_ONLY` or `READ_WRITE`, and exactly
one partition has to have `READ_WRITE`. The build stops if there is none or more
than one, if nobody uses a volume, and if a partition has a volume and a memory
block with the same name.

The partition uses the files with the functions of POSIX
(`tests/posixfiles`). Its root directory has a directory for each of its
volumes, so this is the file "north" on the volume "maps":

    int fd = open("/maps/north", O_RDONLY);

    n = read(fd, buffer, sizeof(buffer));
    close(fd);

And this is a file on another volume with a stream (`tests/streams`):

    FILE *stream = fopen("/log/today", "a");

    fprintf(stream, "%d degrees\n", degrees);
    fclose(stream);

- A volume is empty when the module starts. It keeps its files when a partition
  starts again. The files that the partition had open are closed then.
- Directories can be in directories, to any depth. A name has up to 63 bytes,
  none of which is a slash or a NUL, and a path up to 1023. Capital and small
  letters are different.
- A partition that may only read changes nothing, also not the time of the last
  access. Everything else gives it `EROFS`.
- All of a write is seen or nothing of it, by each partition and at each moment.
  If it goes over several blocks that the file already has, the kernel first
  fills new ones, so for a moment it needs as many free blocks. Without them, it
  writes only the first bytes and tells how many, as if the volume were full.
- A partition that reads never waits for the one that writes. If a file changes
  while it is read, the kernel reads all of the part again.
- A removed file, or one that another file replaces (`rename()`), can still be
  read by those that have it open. Then its blocks are free.
- Of the permissions of a file, those of its owner count, as all partitions are
  the same user.
- If two threads of a partition change files at the same time, one waits for the
  other. A thread that reads waits only for one that uses the same descriptor.
- Nobody can create a file or a directory in the root directory: it has only the
  volumes (`EROFS`).
- At the start, the working directory is the root directory, and `umask()` takes
  no permissions away.
- The working directory is kept as a path. The partition can neither remove nor
  rename it, nor a directory in which it is (`EBUSY`). If the partition that may
  write to the volume does that, the path leads nowhere for the others.
- Two dots lead back only from a directory that is there and in which the
  partition may search, as the standard wants it: `open("nothing/../file", ...)`
  is an error.
- What `write()` has written is where it stays: `fsync()` has nothing to do, and
  neither have the flags `O_SYNC`, `O_DSYNC` and `O_RSYNC`. When the module
  starts again, the volumes are empty.
- `O_SEARCH` and `O_EXEC` are the same. `O_CLOEXEC`, `O_CLOFORK`, `O_NOCTTY`,
  `O_NOFOLLOW`, `O_NONBLOCK` and `O_TTY_INIT` do nothing for a file. A flag that
  the library doesn't know is an error (`EINVAL`).
- A directory has no entries for one dot and two dots, so `st_nlink`, the number
  of its names, is 1.
- A file has no holes: `lseek()` with `SEEK_HOLE` gives its end.
- `read()` from a file directly into the memory of a shared memory object, and
  `write()` from there, give `EFAULT`: the kernel takes only addresses in the
  memory of the partition itself. `fread()` and `fwrite()` can do it, since the
  bytes go through the buffer of the stream.
- A partition can have 16 streams open, with `stdin`, `stdout` and `stderr`
  (`FOPEN_MAX`). A stream of `fopen()` has a buffer of 256 bytes and writes it
  when it is full, which is one call of the kernel. With a larger one from
  `setvbuf()`, there are fewer calls.
- A standard stream uses its descriptor. After `freopen("/log/today", "a",
  stdout)`, or after `close(1)` and an `open()` that gets the number 1,
  `printf()` writes to the file. Nothing gives the stream the console back.
- If a volume gets full, a stream drops the bytes that have no room. The
  function that has written them returns an error, and `ferror()` tells it until
  `clearerr()`. `fwrite()` tells how many objects are in the file, and `ftell()`
  where it ends.
- A stream in the mode `a` begins at the end of the file, and one in the mode
  `a+` at its start, but both always write at the end.
- Input can follow output and output input without the `fflush()` or `fseek()`
  that the standard wants between them.
- `freopen()` without a path can't change the mode of a stream (`EBADF`).
- A stream can't use the descriptor of a socket (`EBADF`): a thread would wait
  there, and hold up the others that use the stream.
- `printf()` and the other output functions don't bring the functions for files
  into the image of a partition: its standard streams reach the console without
  them, until it calls `freopen()`, `fclose()` or `close()`.

The library calls the kernel (`jet_file_open()` and the others in
`<uapi/syscall_map_arinc.h>`), whose paths have neither dots nor a working
directory. If two threads call it themselves to change files of the same volume
at the same time, the first one gets `EBUSY` and has changed nothing.

The kernel has no other file system than this one in RAM, `ramfs.c`, but there
is a place for more. `volume.c` has the system calls: it checks the addresses,
the access and the open files of a partition, and then calls the functions of
the file system that the volume has, a table of the type `jet_file_system_t`
(`<fs/volume.h>`). What a further one needs:

1. A C file in `jetos/kernel/fs` with its functions and its table, and a header
   in `jetos/kernel/include/fs` with the type of what it keeps for each volume
   (`state`). The functions get paths without a slash in front, and copies of
   the open files. No file is closed while they use it.
2. A way to choose it in `config.xml`: an attribute of `<Volume>` in
   `misc/scripts/generate`, and its tables in
   `misc/templates/deployment_kernel.tpl`.
3. Its functions in the table `POINTERS` of
   `misc/scripts/stack_usage/calls.py` (see "The stacks").

They are called with preemption enabled, and by several partitions at the same
time. What disables it has to be short, or the window of another partition
begins late: one step of `ramfs.c` copies two blocks at most, or goes up from a
directory to the root. It looks for a name, and for a part of a file, with
preemption enabled.

## Health monitoring

The health monitor of the kernel finds errors (memory violations, wrong
instructions and system calls, arithmetic errors, missed deadlines, ...), and an
application can raise one. The configuration says who handles an error and how.
In the `config.xml` of the project, `<System_HM_Table>` makes an error one of
the module, and `<Module_HM_Table>` says what happens then: `IGNORE`, `RESET`
(all partitions start again) or `SHUTDOWN` (`tests/levels`). Without an entry, an
error of a partition is left to the partition, and `<HM_Table>` in its own
`config.xml` counts:

    <HM_Table>
        <Error ErrorCode="MEMORY_VIOLATION"
               Code="POK_ERROR_KIND_MEMORY_VIOLATION"
               Level="PROCESS" Action="COLD_START"/>
    </HM_Table>

With `Level="PARTITION"`, the partition does what `Action` says: `IGNORE`,
`IDLE` (it stops), `COLD_START` or `WARM_START`. With `Level="PROCESS"`, its
error handler gets the error, and `Action` counts only if it has none, or as
long as the partition isn't in the mode `NORMAL` (`tests/health`).

An ARINC 653 partition creates the error handler with `CREATE_ERROR_HANDLER()`.
For a POSIX partition, FACE has functions of its own, in `<FACE/HMFM.h>`
(`jetos/libs/libface`): `FACE_HMFM_Initialize()`,
`FACE_HMFM_Create_Fault_Handler()`, `FACE_HMFM_Get_Fault_Status()`,
`FACE_HMFM_Raise_Application_Fault()` and
`FACE_HMFM_Report_Application_Message()`.

    static void handle_fault(void)
    {
        FACE_HMFM_FAULT_STATUS_TYPE fault;
        FACE_HMFM_RETURN_CODE_TYPE ret;
        pthread_t thread;

        FACE_HMFM_Get_Fault_Status(&fault, &ret);
        if (ret == FACE_HMFM_NO_ERROR) {
            (void) memcpy(&thread, &fault.FAILED_THREAD_ID, sizeof(thread));
        }
    }

    FACE_HMFM_Create_Fault_Handler(handle_fault, 8192U, &ret);

What is special:

- The fault handler is a thread that runs before all others. It works as soon as
  it is created, also if the partition is in the mode `NORMAL`. It is the same
  as the error handler of ARINC 653, so a partition can have only one of them.
  Its stack has at least `PTHREAD_STACK_MIN` bytes (4096), from the memory for
  the stacks (`Stacks`). It doesn't count in `<Threads>`.
- The fault handler ends when its function returns, and starts again for the next
  fault. It can't wait for another thread: `pthread_mutex_lock()` gives
  `EDEADLK` if another one has the mutex.
- `FAILED_THREAD_ID` has the bytes of the `pthread_t`, as in the example.
  `FAILED_ADDRESS` is the address of the instruction. `MESSAGE` has the name of
  the error, or what the application has given.
- After the fault handler, the thread with the fault goes on. One that has made
  a mistake makes it again. FACE has no function that ends a thread, so the
  fault handler can only raise a fault itself: this stops the partition
  (`IDLE`).
- For `SIGFPE`, `SIGILL`, `SIGSEGV` and `SIGBUS`, a function of the application
  that handles the signal comes before the fault handler.
- `FACE_HMFM_Report_Application_Message()` writes the message to the console,
  with the name of the partition. It is no fault.

## I/O ports

On x86_64, devices also have registers at I/O ports. A partition may use only
the ports that its `config.xml` names:

    <IO_Ports>
        <!-- The configuration of the PCI devices. -->
        <Port_Range First="0xcf8" Last="0xcff"/>
    </IO_Ports>

The use of another port is an `ILLEGAL_REQUEST` of the process. A port belongs
to one partition only, and none that the kernel uses can be given away: the
build stops for those of the interrupt controllers, the timer, the real-time
clock, the keyboard controller, the system control port B and the two serial
ports (`BOARD_IO_PORTS_ARE_FREE()` in the `<bsp/bsp.h>` of the board). arm64 has
no I/O ports: there, `<IO_Ports>` stops the build.
`jetos/examples/syspart-graphic` shows how a driver gets its ports
(`tests/isolation`).

A partition runs with the I/O privilege level 0, so it can't disable the
interrupts. The I/O permission bitmap of the processor says which ports it may
use; `ja_space_switch()` changes the bitmap at each switch between partitions.

A device can do more than its partition: one with DMA reads and writes any
memory, also that of the kernel and of other partitions. With the ports 0xcf8 to
0xcff, a partition can configure every PCI device, and reset the computer. JetOS
uses no IOMMU, so only a partition that is trusted may get the registers of such
a device, as I/O ports or as a memory block.

## Debugging

The kernel (x86_64 and arm64) has a GDB server which knows the partitions
and their processes. GDB connects to it over the second serial port, and
sees the kernel as process 1 and partition N as process N+2: the threads of
process 1 are the kernel-only partitions (Monitor, GDB), the threads of a
partition's process are its ARINC 653 processes (the last one, IDLE, runs
when no process is ready). While GDB holds the system, the whole module is
stopped and the system time doesn't run, so time slots, deadlines and
timers aren't affected by debugging.

GDB can connect, and interrupt the running system with Ctrl-C, during the
time slots of type GDB in the schedule:

    <Slot Type="GDB" Duration="10ms" />

or at boot if the kernel is built with `-D POK_NEEDS_WAIT_FOR_GDB` (as
`jetos/examples/pure-arinc653-buffer-2-partitions` is: it waits for GDB before
it starts the partitions). A partition's initialization (`main()`) has
usually already run when the first GDB slot comes; to stop in it, wait for GDB
at boot (`KERNEL_DEFINES := POK_NEEDS_WAIT_FOR_GDB` in the example's
`Makefile`): breakpoints set then stay when the partitions' code is
loaded, as they do when a partition starts again.

Run QEMU with the second serial port on a TCP port; QEMU waits for GDB:

    make -C jetos/examples/msections-basic run-gdb

or, without make:

    qemu-system-x86_64 -vga none -m 1G -display none -serial stdio \
        -serial tcp:127.0.0.1:8000,server=on,wait=on \
        -kernel build/x86_64-qemu/jetos/examples/msections-basic/pok.elf

    qemu-system-aarch64 -M virt -cpu cortex-a53 -m 1G -display none \
        -serial stdio -serial tcp:127.0.0.1:8000,server=on,wait=on \
        -kernel build/arm64-qemu/jetos/examples/msections-basic/pok.elf

On arm64 the second serial port exists only if QEMU is given two `-serial`
options (the `virt` board of a recent QEMU, tested with 11.1, then has a
second UART, which the kernel finds in the device tree that QEMU passes);
with one, as in `-nographic`, the GDB partition just idles.

The build also makes `GDB_commands`, next to the image, a GDB script which
attaches GDB to every partition, each with the symbols of its `part.elf`.
It also tells GDB where the sources are, which the debug information names
with `/src` for the top-level directory; without the script, use
`set substitute-path /src <top-level directory>`.
Connect a GDB which supports the target and has Python (such as
`gdb-multiarch`; not, e.g., `arm-none-eabi-gdb`), with the `pok.elf` and
`GDB_commands` of the board QEMU runs (with the other board's, GDB misreads
the registers, e.g. "Invalid hex digit"):

    make -C jetos/examples/msections-basic debug-gdb    # with the host's GDB

or, without make (on arm64, with `build/arm64-qemu`):

    d=build/x86_64-qemu/jetos/examples/msections-basic
    gdb-multiarch $d/pok.elf -ex "source $d/GDB_commands" \
        -ex 'target extended-remote 127.0.0.1:8000'

`gdb-multiarch` is in the build image; on macOS, run it there (from the
top-level directory) and connect to QEMU on the host:

    d=build/x86_64-qemu/jetos/examples/msections-basic
    docker run --rm -it --add-host=host.docker.internal:host-gateway \
        -v "$PWD:$PWD" -w "$PWD" chpok-build \
        gdb-multiarch $d/pok.elf -ex "source $d/GDB_commands" \
        -ex 'target extended-remote host.docker.internal:8000'

The system is already running when GDB connects: resume it with
`continue` (not `run`, which would start `pok.elf` on the host).

Breakpoints, hardware breakpoints (`hbreak`) and watchpoints (in the debug
registers: together up to four on x86_64; six breakpoints and four
watchpoints on arm64), stepping, the floating point registers (x87 and SSE;
FP/SIMD on arm64), and reading and writing memory work per partition,
although all partitions use the same addresses. The kernel's code can be
debugged too (in inferior 1, see below). A breakpoint on a function is
inserted in every partition which has it (GDB 14 and later: `break main
inferior 2`); a line of a partition's source is given with its path, e.g.
`break P1/src/main.c:34`. `detach` lets the system go on. `make gdb-test`
(`make BSP=arm64-qemu gdb-test`) runs `tests/gdbserver` with GDB.

Limitations: the server is all-stop (resuming resumes the whole module) and
steps only the thread which has stopped last (interrupts are disabled for
the stepped instruction, so no other thread runs meanwhile, unless the
instruction is a system call which waits); a stop in the kernel's code (a
breakpoint or watchpoint in a system call or an interrupt handler) is
reported for the thread of the GDB partition, which stands for the kernel
(the partition's own thread is shown where it has entered the kernel);
breakpoints in the code the server itself uses (the serial driver, string
functions) are fatal; memory blocks can't be read yet; breakpoints left by
a GDB which has gone without detaching stop the system until GDB connects
again; on arm64, debug exceptions are masked in the exception entry and
return code and in the server itself, so breakpoints and watchpoints don't
fire there.

`next` in a polling loop, such as the GDB partition's own
(`pok_gdb_thread()`, where GDB stops after Ctrl-C), doesn't end until the
loop exits; stop it with Ctrl-C. GDB then still takes the step for
unfinished and resumes it when another inferior is detached, so resume
(e.g. `continue`) before `detach inferiors ...`.

QEMU's own gdb stub works on both architectures, without knowledge of the
partitions (`make run-stopped` and `make debug` in an example directory).

## Hypervisor

`hypervisor/` is a small hypervisor that runs several JetOS images
(`pok.elf`) side by side, on x86_64 or on arm64. Each image runs in its own
virtual machine (VM) with its own RAM, CPUs and serial ports, as an XML
file describes. The VMs are isolated from each other, and JetOS partitions
the applications inside each VM as usual. The same configuration file
works on both architectures; `BSP=arm64-qemu` selects arm64, as for the
examples.

- **x86_64** (`x86_64-qemu` images): AMD SVM with nested paging. QEMU
  emulates both without KVM (TCG), so it runs in QEMU on any host,
  including Macs with Apple silicon (`-cpu qemu64,+svm,+npt`). QEMU's TCG
  doesn't emulate Intel VMX. With KVM on an AMD Linux host, nested SVM
  should also work (`HV_ACCEL=kvm sh <...>/qemu.sh -cpu host`), but that
  hasn't been tested.
- **arm64** (`arm64-qemu` images): the hypervisor runs at EL2 on QEMU
  `virt` with the virtualization extensions and a GICv2
  (`-machine virt,virtualization=on,gic-version=2`), with stage-2
  translation and the GIC's virtual CPU interface. It runs under TCG. On
  Apple silicon, HVF gives a guest no EL2 on M1 and M2.

### Building and running

A configuration of the hypervisor is a `config.xml` with a Makefile next to it
(see "The Makefiles"), in `hypervisor/examples/<name>`. Run these commands from
the top-level directory. Like the examples, they are built in the Docker build
image:

    make hv                      # hypervisor/examples/hv-two-vms
    make hv HV=<name>            # hypervisor/examples/<name>
    make hv HV_CONFIG=<file>     # any other one in the repository
    make run-hv                  # build, then run it in QEMU
    make hv-test                 # the hypervisor tests (tests/hypervisor)
    make BSP=arm64-qemu run-hv   # the same on arm64 (BSP= for any of these)

`make hv` first builds the JetOS projects that the configuration names, for
`BSP`. Then it builds the hypervisor. The results go to the directory of the
configuration file under `build/<BSP>/`, for example
`build/x86_64-qemu/hypervisor/examples/hv-two-vms/`:

    hv.elf          the hypervisor, with the VMs' images embedded and
                    its CRC-32 (see Image check below)
    qemu.sh         runs hv.elf in QEMU with the right CPUs, RAM and
                    serial ports
    hv_config.c,    generated from the configuration
    hv_images.S,    (hypervisor/scripts/hvconfig.py); dtbN.bin is the
    imageN.bin,     device tree of VM N (arm64)
    dtbN.bin

`make clean-hv` removes only what was built of the hypervisor.

`qemu.sh` connects the serial ports in COM order:
- the hypervisor's console goes to the terminal (stdio);
- each VM's console goes to the file `<vm>.log` next to `qemu.sh`;
- each GDB port goes to a TCP port, starting at 8100 (`GDB_PORT` changes
  the first one);
- unused ports are left unconnected.

To watch a VM's console:

    tail -f build/x86_64-qemu/hypervisor/examples/hv-two-vms/vm1.log

`HV_COM1`, `HV_COM2`, ... replace the QEMU `-serial` value of a port. For
example, to type into a VM's console (the JetOS monitor):

    HV_COM3=tcp:127.0.0.1:8200,server=on,wait=off \
        sh build/x86_64-qemu/hypervisor/examples/hv-two-vms/qemu.sh
    nc 127.0.0.1 8200

On x86_64, `qemu.sh` runs all CPUs in one thread of QEMU (`-accel
tcg,thread=single`). With a thread for each CPU, which is QEMU's default,
its TCG has a data race (QEMU 11.1.0, and its development version of
December 2026): an `fxrstor` on any CPU also writes a word of the state of
CPU 0, and this can undo that a `vmrun` of CPU 0 has just switched nested
paging on. The VM on CPU 0 then stops, about once in 150 runs of the test
`apex-mutex`:

    [hv] apex: shutdown (triple fault)

The hypervisor isn't at fault, and a real processor doesn't do this.
`HV_ACCEL` replaces the value of `-accel`, for example `HV_ACCEL=tcg` with
a QEMU that is repaired.

Further arguments of `qemu.sh` are passed to QEMU. Stop QEMU with Ctrl-C
(or `kill`). The hypervisor console shows the VMs and what happens to
them:

    [hv] JetOS hypervisor: 2 VM(s), 3 CPU(s)
    [hv] image CRC-32 0x7bce13d8 OK (659 KiB)
    [hv] TSC 1000381 kHz, local APIC timer 62552 kHz
    [hv] 127 MiB of RAM, 3 CPU(s)
    [hv] vm1: 64 MiB at 0x400000, 1 CPU(s) from CPU 0, console COM2, GDB none
    [hv] vm2: 32 MiB at 0x4400000, 2 CPU(s) from CPU 1, console COM3, GDB COM4
    [hv] vm2: vCPU 1 parked on CPU 2 (the guest uses one CPU)
    [hv] vm2: starts on CPU 1
    [hv] vm1: starts on CPU 0

On arm64 (`make BSP=arm64-qemu run-hv`):

    [hv] JetOS hypervisor (arm64): 2 VM(s), 3 CPU(s)
    [hv] image CRC-32 0x6f9067a8 OK (669 KiB)
    [hv] GICv2 with virtualization, 4 list registers; counter 62500 kHz
    [hv] 128 MiB of RAM, 3 CPU(s)
    [hv] vm1: 64 MiB at 0x40200000, 1 CPU(s) from CPU 0, console COM2, GDB none
    [hv] vm2: 32 MiB at 0x44200000, 2 CPU(s) from CPU 1, console COM3, GDB COM4
    [hv] vm2: vCPU 1 parked on CPU 2 (the guest uses one CPU)
    [hv] vm2: starts on CPU 1
    [hv] vm1: starts on CPU 0

### Image check

After linking, `hypervisor/scripts/hvcrc.py` writes a CRC-32 of the image into
`hv.elf`. At boot, before anything else, the hypervisor computes the CRC
of its loaded image again (`hypervisor/core/crc.c`) and compares the two.
If they differ, it prints both and halts. It starts no VM and no other
CPU:

    [hv] image CRC-32 mismatch: expected 0x7bce13d8, actual 0x8fc7b7dd
    [hv] fatal error on CPU 0: the hypervisor image is corrupted

The CRC covers the loaded image from its start up to the CRC word that
follows `.rodata` (see `hypervisor/bsps/<bsp>/ldscripts/hv.lds`). That includes
the ELF headers, the code, the constants, the VM table and the VMs' images
(and device trees, on arm64). It doesn't cover `.data`, a few variables
that are written before the check: on x86_64, the Multiboot information
address, and the GDT, where the CPU sets the accessed bits. To check a
file on disk:

    python3 hypervisor/scripts/hvcrc.py --check \
        build/x86_64-qemu/hypervisor/examples/hv-two-vms/hv.elf

The CRC is the one of zlib and Ethernet (IEEE 802.3). In an image of this
size it detects every 1- or 2-bit error and every burst of up to 32 bits;
other errors go unnoticed with a probability of about 1 in 4 billion. It
protects against accidental corruption, such as a bad copy or storage
error or a truncated file. It doesn't protect against deliberate changes:
the CRC is in the image itself, so whoever changes the image can also
change the CRC. A cryptographic hash (MD5, SHA-256) stored in the same
place wouldn't help with that either. That needs a signature checked by
an earlier, trusted boot stage.

### Configuration

`hypervisor/examples/hv-two-vms/config.xml`:

    <Hypervisor>
        <Console Port="COM1"/>

        <VM Name="vm1" CPUs="1" Memory="64MiB"
            Project="../../../jetos/examples/inter_partition_sampling">
            <Console Port="COM2"/>
        </VM>

        <VM Name="vm2" CPUs="2" Memory="32MiB"
            Project="../../../jetos/examples/msections-wait">
            <Console Port="COM3"/>
            <Gdb Port="COM4"/>
        </VM>
    </Hypervisor>

| Element / attribute  | Meaning |
|----------------------|---------|
| `Hypervisor/Console` | The hypervisor's own console (optional). |
| `VM`                 | One to eight VMs. |
| `VM/@Name`           | 1-30 characters (letters, digits, `_ . -`), unique (case is ignored). |
| `VM/@Image`          | The JetOS `pok.elf`, relative to the configuration file, built for the hypervisor's `BSP`; `{bsp}` is replaced by it. On x86_64, any ELF works if it has a Multiboot header with load addresses, as JetOS has; on arm64, any ELF loaded above 0x40010000. |
| `VM/@Memory`         | Guest RAM in bytes, or with `KiB`, `MiB` or `GiB`. It must be a multiple of 2 MiB and at most 1 GiB. JetOS needs 16 MiB plus the memory of its partitions (they start 16 MiB into the RAM, on both architectures). |
| `VM/@CPUs`           | Physical CPUs reserved for the VM (default 1). |
| `VM/Console`         | The host serial port that becomes the guest's console: its COM1 on x86_64, its first PL011 on arm64 (optional; without it, the console's output is lost). |
| `VM/Gdb`             | The host serial port that becomes the guest's port for the JetOS GDB server: its COM2 on x86_64, its second PL011 on arm64 (optional). |

The serial ports are:
- x86_64: QEMU's four ISA ports, COM1 (0x3F8), COM2 (0x2F8), COM3 (0x3E8)
  and COM4 (0x2E8);
- arm64: COM1 and COM2 are the PL011s of `virt` (0x09000000 and
  0x09040000), COM3 to COM16 are 16550s on the PCI bus (QEMU `pci-serial`,
  which `qemu.sh` puts in PCI slot 0x10 + n - 3 for COMn).

Each port can be used at most once. There can be at most 16 CPUs in all
on x86_64, and 8 on arm64 (GICv2). The VMs and the hypervisor must fit
into 3 GiB of RAM. `hypervisor/scripts/config.xsd` is the schema. `hvconfig.py`
checks everything else, including the images: an image of the other
architecture, or one that doesn't fit into its `Memory`, is an error.

### What a VM sees

#### x86_64

The hypervisor loads the image the way a Multiboot loader (QEMU `-kernel`)
does. It starts the image in 32-bit protected mode, with the Multiboot
information (memory sizes and a memory map) at 0x9000. Guest-physical
memory from 0 to `Memory` is RAM, and any access outside it stops the VM.

| I/O ports            | What the VM gets |
|----------------------|------------------|
| 0x20-0x21, 0xA0-0xA1 | The 8259A interrupt controller pair (emulated). |
| 0x40-0x43, 0x61      | The 8254 timer and port B (emulated). Channel 0 gives IRQ 0 at the programmed rate, or once in mode 0; channel 2 is used to calibrate the TSC. |
| 0x70-0x71            | The real-time clock, an MC146818 (emulated): its clock registers give the host's time; its other registers read 0 and writes to its data port are ignored. |
| 0x3F8-0x3FF (COM1)   | The VM's console port. Accesses are forwarded, or go straight to the port if it is the host's COM1. |
| 0x2F8-0x2FF (COM2)   | The VM's GDB port. Accesses are forwarded, or go straight to the port if it is the host's COM2. |
| 0x64, 0xCF9          | Writing 0xFE to 0x64, or a reset to 0xCF9, resets the VM: its image is loaded again and it restarts. |
| Other ports          | Read as all ones; writes are ignored. The hypervisor console reports the first access to each port. |

The VM has no local APIC, I/O APIC or PCI devices, so the `syspart-*`
examples don't run in a VM. RDTSC runs directly, and the VM's TSC starts at
0. CPUID returns the host's values, except that SVM and the APIC are
hidden, it reports one CPU and it sets the "hypervisor present" bit. MSRs
are emulated: EFER, PAT, the system call MSRs and the segment base MSRs
work, and all others read 0.

A VM stops when it accesses memory outside its RAM, triple-faults, halts
with interrupts disabled, or runs an unsupported instruction.

JetOS lets channel 0 of the 8254 timer interrupt once, at the next moment at
which it has something to do (mode 0). A hypervisor built before 2026-12-27
gives interrupts only in the periodic modes, so a JetOS image that is newer
hangs in its VMs: build both again. Older images run in the new hypervisor.

#### arm64

The hypervisor loads the image the way QEMU's ELF loader does: its
segments at their addresses. It starts the image at EL1 with the MMU off,
exceptions masked and x0 pointing to the VM's device tree, which
`hvconfig.py` generates and the hypervisor puts at the start of the RAM.
The VM sees the devices of QEMU `virt` that JetOS uses:

| Guest-physical       | What the VM gets |
|----------------------|------------------|
| 0x08000000           | The GICv2 distributor (emulated: interrupts 0-31, one CPU). |
| 0x08010000           | The GICv2 CPU interface: the host GIC's virtual CPU interface, used directly. |
| 0x09000000           | The console PL011. It is the host's PL011 itself if the console port is COM1 or COM2; otherwise each access goes through the hypervisor, which forwards the data to the host port. |
| 0x09010000           | The PL031 RTC (emulated, the host's time). |
| 0x09040000           | The GDB port PL011, as the console one. It is in the device tree only if the VM has a `Gdb` port. |
| 0x40000000-...       | The VM's RAM (`Memory` bytes). |
| Anything else        | An access stops the VM. |

The VM has its CPU's virtual timer and counter (the counter starts at 0),
and the timer interrupt comes through the virtual CPU interface. PSCI
calls (`hvc` or `smc`) answer for a VM with one CPU: `SYSTEM_RESET`
resets the VM (its image is loaded again and it restarts), `SYSTEM_OFF`
and `CPU_OFF` stop it. MPIDR reads as the vCPU number. The VM has no PCI
devices, so the `syspart-*` examples don't run in a VM.

The arm64 BSP is made for this. Its partitions start 16 MiB into the RAM,
as on x86_64. Its timer interrupt lowers the line of the timer before the end
of interrupt: in a VM, the guest's end of interrupt ends the physical timer
interrupt too, which would come again at once if the timer's line were
still high. arm64 images built before these changes don't run in a VM: their
kernel reads address 0xf8 when it switches to the idle context (fixed in
`jetos/kernel/core/sched_arinc.c`), which stops the VM. Rebuild them.

A VM stops when it accesses memory outside its RAM, accesses an emulated
device with an instruction the hypervisor can't emulate (one without a
syndrome, such as `ldp`), takes an SError, or runs AArch32 code.

#### Both

Each vCPU runs on its own physical CPU, so the VMs don't share CPU time.
JetOS uses one CPU. A VM's first vCPU runs the image; the others are parked
(reserved for a JetOS with SMP support). When a VM stops, the hypervisor
prints the reason and the VM's registers, and the other VMs keep running.

### Debugging a VM

Each VM runs its own JetOS GDB server (see Debugging above) on its guest
COM2, which the VM's `Gdb` element connects to a host serial port. One GDB
can be connected to each VM that has a `Gdb` port, at the same time. When
GDB stops a VM, only that VM stops; the other VMs keep running.

1. Give the VM a GDB port in the configuration (`<Gdb Port="COM4"/>`).
   Give its image's schedule a GDB slot (`<Slot Type="GDB" .../>`), or
   build the image with `POK_NEEDS_WAIT_FOR_GDB` to make it wait for GDB at
   boot.

2. Build and run the hypervisor:

       make run-hv

   `qemu.sh` connects the VMs' GDB ports to TCP ports in VM order: 8100
   for the first VM that has a `Gdb` port, 8101 for the next one, and so
   on (`GDB_PORT=<port>` sets the first one). By default QEMU doesn't wait
   for GDB (`wait=off`). To attach before anything runs, replace the port
   with one that waits. QEMU then starts no CPU until GDB connects:

       HV_COM4=tcp:127.0.0.1:8100,server=on,wait=on \
           sh build/x86_64-qemu/hypervisor/examples/hv-two-vms/qemu.sh

3. Connect GDB with the VM's image (`pok.elf` and `GDB_commands` of its
   project). For example, for vm2 of `hv-two-vms` (msections-wait,
   TCP port 8100), from the top-level directory, through the build image
   on macOS:

       d=build/x86_64-qemu/jetos/examples/msections-wait
       docker run --rm -it --add-host=host.docker.internal:host-gateway \
           -v "$PWD:$PWD" -w "$PWD" chpok-build \
           gdb-multiarch $d/pok.elf -ex "source $d/GDB_commands" \
           -ex 'target extended-remote host.docker.internal:8100'

   On a Linux host, run `gdb-multiarch` directly with
   `target extended-remote 127.0.0.1:8100`. On arm64, use the files in
   `build/arm64-qemu/`. Everything in Debugging above works the same
   way (inferiors per partition, breakpoints, `continue` rather than
   `run`, `detach`).

To debug several VMs at once, give each one a `Gdb` port and start one GDB
per TCP port. On x86_64 there are only four serial ports, so with two
consoles and two GDB ports, the hypervisor console has to go. For example:

    <Hypervisor>
        <VM Name="vm1" Memory="64MiB"
            Project="../../../jetos/examples/inter_partition_sampling">
            <Console Port="COM1"/>
            <Gdb Port="COM2"/>       <!-- TCP 8100 -->
        </VM>
        <VM Name="vm2" Memory="32MiB"
            Project="../../../jetos/examples/msections-wait">
            <Console Port="COM3"/>
            <Gdb Port="COM4"/>       <!-- TCP 8101 -->
        </VM>
    </Hypervisor>

A VM uses a port directly when its console is the host's COM1 or its GDB
port the host's COM2 (x86_64), or when the port is COM1 or COM2, the
PL011s (arm64). Otherwise each access to the port goes through the
hypervisor, which works but is slower. `make hv-test` runs
`tests/gdbserver/run_gdb_test.sh` against a VM that uses its ports
directly (`tests/hypervisor/gdb`).

The hypervisor itself is debugged with QEMU's gdb stub. Each physical CPU
is a GDB thread:

    sh build/x86_64-qemu/hypervisor/examples/hv-two-vms/qemu.sh -s -S
    gdb-multiarch build/x86_64-qemu/hypervisor/examples/hv-two-vms/hv.elf \
        -ex 'target remote 127.0.0.1:1234'

(From the build image: `target remote host.docker.internal:1234`.)

### Files

    hypervisor/Makefile         builds a library in core/ and in each package,
                                and the examples (misc/make/RULES.hypervisor)
    hypervisor/scripts/         (see its README)
      hvconfig.py               makes the files of a configuration;
                                configuration.py, vm_image.py and
                                device_tree.py belong to it
      config.xsd                the schema of a configuration
      hv_config.c.tpl           the template of the VM table
      hvcrc.py                  image check (CRC-32 written after linking)
    hypervisor/core/            common: CPUs and vCPUs (cpus.c), VM RAM
                                (vm.c), console (console.c, printf.c),
                                image check at boot (crc.c); links to files
                                of JetOS (see "Source tree")
    hypervisor/include/hv/      hv.h (data structures and interfaces
                                between the parts), config.h (the
                                generated VM table)
    hypervisor/csps/x86_64/     the processor, x86_64:
      src/entry.S, main.c,      Multiboot entry, long mode, start-up, APs
      smp.c
      src/lapic.c, idt.c,       local APIC timer and interrupts
      isr.S
      src/svm.c, svm_run.S      SVM: VMCB, run loop, exit handling
      src/multiboot.c, npt.c    image loading, nested page tables
      include/arch/             svm.h (VMCB), x86.h (instructions),
                                arch.h, config.h, internal.h
    hypervisor/bsps/x86_64-qemu/  the board, x86_64:
      src/acpi.c, pit.c         ACPI MADT, physical legacy timers
      src/ioport.c, vpic.c,     the VMs' I/O ports and emulated devices
      vpit.c, vrtc.c, vuart.c,  (PICs, PIT, real-time clock, serial
      uart.c                    ports), the host's serial ports
      ldscripts/hv.lds          linker script
    hypervisor/csps/arm64/      the processor, arm64:
      src/entry.S, main.c,      EL2 entry, start-up, EL2 page tables,
      mmu.c, smp.c              other CPUs
      src/vectors.S, vcpu.c     exception vectors, guest entry and exit,
                                run loop, exit handling
      src/load.c, stage2.c,     image loading, stage-2 tables, emulated
      mmio.c                    device accesses
      include/arch/             arm64.h (instructions), arch.h, config.h,
                                internal.h
    hypervisor/csps/common/     the processor, the same on both:
      src/smp.c, load.c         waiting for a CPU to come online,
                                clearing the RAM of a VM
    hypervisor/bsps/arm64-qemu/   the board, arm64:
      src/fdt.c, psci.c         QEMU's device tree, PSCI
      src/gic.c, vgicd.c        the host GIC and the virtual timer
                                interrupt, the VMs' distributor
      src/vuart.c               the VMs' PL011s and PL031
      src/uart.c, pci.c         the host's serial ports (PL011s, PCI
                                16550s)
      ldscripts/hv.lds          linker script
    hypervisor/examples/        configurations
    tests/hypervisor/           hypervisor tests (make hv-test)

## Testing

The tests under `tests/` check the APEX services against ARINC 653, the ports
between partitions (`tests/ports`), a partition with as many processes as
possible (`tests/processes`) or with as many buffers, events, ... as possible
(`tests/objects`), the two environments of a partition (`tests/threads`), the
mutexes and semaphores of POSIX (`tests/sync`), its signals (`tests/signals`)
and its timers (`tests/timers`), its message queues (`tests/mqueue`), the
calendar time (`tests/calendar`), its shared memory (`tests/sharedmem`), its
sockets with their addresses and names (`tests/sockets`) and the wait for
several of them (`tests/select`), the files on volumes (`tests/files`), the
functions of POSIX for them (`tests/posixfiles`) and their streams
(`tests/streams`), the memory blocks (`tests/memblocks`), the isolation of the
partitions (`tests/isolation`), the start of the slots (`tests/timing`), the
output of the console in short slots (`tests/console`), the wait queues of
critical sections (`tests/msections`), the health monitoring (`tests/health`,
`tests/levels`), the C library (`tests/libc`) and the mathematical library
(`tests/libm`). They are built like the examples
and run in QEMU on the host, so `qemu-system-x86_64` / `qemu-system-aarch64`
must be installed:

    make run                     # build and run all tests for x86_64
    make BSP=arm64-qemu run      # the same for arm64
    make run-mutex               # one test
    make run VERBOSE=0           # only the results, not the test output
    make config-test             # a wrong config.xml has to stop the build
    make hv-test                 # the hypervisor tests (x86_64)
    make BSP=arm64-qemu hv-test  # the hypervisor tests on arm64
    make coverage                # what the tests run of the code (x86_64)

See `tests/README` for what each test covers and how to add one.

`SANITIZE=1` builds the C code of the kernel, the libraries, the partitions and
the hypervisor with the checks of `-fsanitize=undefined`, for
testing only:

    make SANITIZE=1 run               # the tests, with the checks
    make BSP=arm64-qemu SANITIZE=1 run
    make SANITIZE=1 hv-test

Each operation whose behaviour C leaves undefined is then checked (signed
overflow, shifts, indexes out of bounds, null and misaligned pointers,
accesses beyond an object, ...). There is no run-time library to print a
message: a failed check executes a trapping instruction (`ud2` on x86_64,
`brk` on arm64), which the kernel reports as an invalid opcode or an
exception at an address (`llvm-addr2line -e pok.elf <address>`, in the
build image, gives the line). The code is about three times larger.
This build has a directory of its own, `build/<board>-sanitize`.

### Coverage

`make coverage` measures which parts of the kernel and of the libraries the
tests execute, for the analysis of the structural coverage:

    make coverage                   # x86_64
    make BSP=arm64-qemu coverage    # arm64
    make coverage TESTS=mutex       # only one test (or TESTS="apex mutex")

It builds the tests with `COVERAGE=1`, runs them in QEMU, `tests/gdbserver` also
with GDB, and writes into `build/coverage/<board>`, in place of the last report:

- `summary.txt`: the coverage of each directory and file, in percent;
- `kernel/index.html` and `libs/index.html`: every source with the number of
  times that its lines and branches were run, and the table of the conditions
  of each decision;
- `kernel.lcov` and `libs.lcov`: the same for other tools.

#### The report

`kernel/index.html` lists the files of the kernel. Green is 100 %, yellow 80 %
and more, red less:

![The list of the files of the kernel with their coverage in
percent](jetos/kernel/coverage/images/coverage-index.png)

| Column | What is covered |
|---|---|
| functions | A function that was called. |
| lines | A line on which a statement was executed. |
| regions | A piece of code between two branches, all of whose statements were executed. This is the exact statement coverage: a line with several statements is covered if one of them was executed, a region isn't. |
| branches | An outcome, true or false, of a condition, or a `case` of a `switch`. For a decision with one condition, this is its decision coverage. |
| MC/DC | A condition of a decision with two or more conditions, if two runs show that it changes the outcome by itself: the two differ in the outcome, in this condition, and in no other condition that both evaluated (`&&` and `\|\|` don't always evaluate the condition on their right). A condition that is constant isn't counted. |

A click on a file shows its source. This is a function of the GDB server
(`jetos/kernel/debug/gdbserver.c`), which gives the value of a hexadecimal
digit:

<img src="jetos/kernel/coverage/images/coverage-source.png" width="750"
alt="A function with its counts, branches and MC/DC tables">

- "Count" is the number of times that the line has run (25.8k is about 25,800).
- What no test has run is red: here, `c` was never a capital letter.
- "Branch" says how often each condition was true and false. In line 3380, the
  second condition was never false: no test has given a character after `f`.
- "Executed" lists the ways in which the conditions of a decision have come out:
  T is true, F is false, and `-` is a condition that wasn't evaluated. Below,
  for each condition, are the two ways that show that it changes the outcome by
  itself, or "not covered". In line 3378, this is shown for both conditions
  (100 %), in line 3380 only for the first one (50 %), and in line 3382 for
  none.

#### On a board

With `COVERAGE=1`, the compiler adds counters to the code of the kernel and of
the libraries, not to that of the tests, and the kernel prints them on the
console as text: half a second after every partition has printed its line with
`DONE:`, or at a fatal error. So the coverage is measured in the same way on
every board that has a console, in QEMU, or in a VM:

    make BSP=<board> COVERAGE=1 tests
    (for each test: run build/<board>-coverage/tests/<test>/pok.elf on the
    board, wait for the line "@cov end" on its console, and save the output into
    a file)
    make BSP=<board> coverage-report LOGS="apex.txt mutex.txt"

The files with the output have to be in the repository, since only that is
mounted in Docker. Each file may have other text before, between and after the
counters, such as the time that a terminal program writes before each line. The
report finds the test by the checksum of its code, and refuses a file whose
counters are damaged or not complete, or of another build. The counters of a
test are 4 to 16 KB of text, which take one or two seconds at 115200 baud.

The counters of a partition that starts again are added up, in the memory of the
kernel. No source of the kernel is changed for all this, and its objects are the
same as without the output: the linker adds `jetos/kernel/coverage/coverage.c`
to the image. A new BSP needs the sections `__llvm_...` in its two linker
scripts, as those of the other boards have them, and memory for images that are
up to three times larger.

The tools of LLVM add up the counters of all tests
(`misc/scripts/coverage/coverage_report.py`). The kernel and the libraries have
separate reports, because both have a `strlen()`, a `printf()`, ... The report
of the libraries is about all of their code, also about the files that no test
uses, and that the linker therefore leaves out of the images.

A few things aren't measured: the assembly files, which have no counters, the
hypervisor, and a test that hangs, which prints nothing. The failure of an
`assert()` counts as an outcome of its condition, which no correct run covers.

Like `SANITIZE`, `COVERAGE` is a build of its own, in
`build/<board>-coverage`. The two can't be used together.

#### Reading the counters

`coverage_report.py` reads the counters from the output of the console, so
nobody has to do it by hand. This is what the lines mean. They begin with
`@cov`, and all numbers in them are hexadecimal:

| Line | Meaning |
|---|---|
| `@cov p <code> <n> <m> <name>` | The kernel or a partition begins: the checksum of its code (CRC-32), the number of its counters, the number of the bytes with the bits of its decisions, and its name. |
| `@cov c +<i> <value> ...` | Its counters. `+<i>` is the index of the next value; the values after it have the next indexes. Counters that are 0 are left out. |
| `@cov b +<i> <value> ...` | The bytes with the bits of its decisions, in the same way. |
| `@cov e <checksum>` | The end of the kernel or the partition: the checksum (CRC-32) of all its counters and bytes. |
| `@cov end` | The end of all counters. The system goes on, but the output can be saved now. |

An example, from `tests/mutex`:

    @cov p 3d907987 92a 94 kernel
    @cov c +1 1 +30 1 +35 1 4 4 4 4 +3f 69 69 69 +43 67 67 +46 2 +6c 2
    ...
    @cov b +3 3 +7 8 +9 8 1 c +f 1 2 +17 4 1 +1b bf +1d 3 7 2a 2d 8b
    ...
    @cov e ce2b236e
    @cov p 22f78f8f 44d 45 P1
    ...
    @cov end

- The kernel has 0x92a (2,346) counters and 0x94 (148) bytes with bits.
- Counter 0x1 is 1, counter 0x30 is 1, counter 0x35 is 1, the counters 0x36 to
  0x39 are 4 each, and the counters 0x3f to 0x41 are 0x69 (105) each. Counter 0
  isn't there, so it is 0.

What the numbers say:

- A counter is the number of times that a piece of the code has run: a function
  from its beginning, the body of an `if` or of a loop, ... If it is 0, no test
  has run this piece. The compiler leaves out the counters that it can compute
  from others: the `else` of an `if` has run as often as the `if` without its
  body.
- A decision with two or more conditions has one bit for each way in which they
  can come out. `a && b` has three: `a` is false; `a` is true and `b` is false;
  both are true. A bit is 1 if the decision has gone this way at least once.
  Two such ways together show that a condition changes the outcome by itself
  (MC/DC).
- Which counter belongs to which line of the source is only in the ELF file
  (the sections `__llvm_covmap` and `__llvm_covfun`, which aren't loaded). That
  is why the report needs the images of the same build, and checks this with the
  checksum of the code.
- Two runs of the same test don't have exactly the same numbers in the kernel:
  the longer a run takes, the more often the timer interrupt and the scheduler
  run. The coverage hardly changes: only a branch that depends on the moment of
  an interrupt may be run once and not the other time.

## System requirements

The system requirements (SRQs) are written in DocBook 5, in the directory
`docs/` of what they are about: a book, `<name>.xml`, and its chapters, in
`SRQs/`. `make docs` builds a PDF of each book:

| Document | Source | Contents |
|----------|--------|----------|
| `build/docs/JetOS_SRQs.pdf` | `jetos/kernel/docs` | JetOS: the kernel (`jetos/kernel`, `jetos/csps`) and its board support packages (`jetos/bsps`) |
| `build/docs/Hypervisor_SRQs.pdf` | `hypervisor/docs` | the hypervisor (`hypervisor`) |
| `build/docs/Libc_SRQs.pdf` | `jetos/libs/libc/docs` | the C library of the partitions (`jetos/libs/libc`) |
| `build/docs/Libm_SRQs.pdf` | `jetos/libs/libm/docs` | the mathematical library of the partitions (`jetos/libs/libm`) |

The C library `libc` and the mathematical library `libm` follow POSIX.1-2024
(IEEE Std 1003.1-2024) as a subprofile (see "The libraries and POSIX.1-2024").
Their two documents state that profile and require each of its interfaces with
the behaviour that the standard specifies, and the choices that the standard
leaves to the implementation. The standard may be read and kept only for
personal use: the documents, the requirements and the comments are written in
our own words and refer to it by volume and name (`XSH strlen()`, `XBD
<string.h>`), and no text of it goes into the repository. The other libraries
(`libarinc653`, the ARINC 653 APEX interface, `libface` and `libcore`) and the
system partitions (`jetos/syspart`) are not covered by these documents.

    make docs                    # these documents, then the function
                                 # documentation
    make docs-srqs               # only the requirements documents and the FACE
                                 # conformance
    make docs-JetOS_SRQs         # one of them
    make docs-trace              # the traceability check only

A document is a `<book>` that includes its chapters with XInclude, one
file per chapter. A requirement is a section of its chapter, whose
`xml:id` and title are its identifier, `SRQ_JET_<AREA>_<NNN>` (JetOS),
`SRQ_HV_<AREA>_<NNN>` (the hypervisor), `SRQ_LIBC_<AREA>_<NNN>` (the C
library) or `SRQ_LIBM_<AREA>_<NNN>` (the mathematical library), where the
area is that of the
chapter; an identifier is never changed, nor used again. A requirement
states one behaviour with exactly one "shall"; a requirement with two is
split into two, the first keeping the identifier and the second getting
the next free number of the area, and the HLRs that were traced from it
are traced from the part that they implement:

    <section xml:id="SRQ_JET_TIME_002" role="requirement">
      <title><phrase role="srq">SRQ_JET_TIME_002</phrase></title>
      <para>JetOS shall give the system time to a partition that asks for
      the time of the real-time clock.</para>
      <formalpara>
        <title>Rationale</title>
        <para>...</para>
      </formalpara>
      <formalpara>
        <title>Verification</title>
        <para>Test.</para>
      </formalpara>
      <formalpara>
        <title>Traces To:</title>
        <para>HLRQ_SYSCALL_POK_CORE_SYSCALL_INTERNAL_03
          HLRQ_TIME_POK_CLOCK_GETTIME_01</para>
      </formalpara>
    </section>

`make docs` checks each book against the DocBook 5 RELAX NG schema with
`xmllint` (an invalid book stops the build) and makes the PDF with
`dblatex` and the settings of `misc/configs/docs/srqs.xsl`, both in the build
image. The links of the `Traces To:` fields need the document of each HLR, which
`misc/scripts/check_source/trace.py --hlrdocs` lists from the C files. `make`
prints the number of overfull lines of each document; the output of `dblatex` is
in `build/docs/<name>/dblatex.log`.

### Requirements traceability

The system requirements are refined into high level requirements (HLRs)
and low level requirements (LLRs), which are written in the `@hlr` and
`@llr` fields of the headers of the functions that implement them (see
"Function documentation"):

- Each HLR and each LLR has exactly one "shall", as each SRQ has: a
  requirement with two is split into two requirements, each with its
  own identifier and traces.
- An HLR states what a function shall do, seen from its callers. It is
  traced from one or more SRQs of its program (`SRQ_JET_*` from
  `jetos/kernel`, `jetos/csps` and `jetos/bsps`, `SRQ_HV_*` from
  `hypervisor/`, either from the C files that both programs have,
  `SRQ_LIBC_*` from `jetos/libs/libc` and `SRQ_LIBM_*` from
  `jetos/libs/libm`), which it lists after `Traced From:`, and it traces
  to the LLRs of the same function that implement it, which it lists after
  `Traces To:`. The HLRs describe the function as a black box: its
  inputs, its outputs and what a caller observes (functional behaviour,
  timing, interfaces and the handling of failures), never its locals or
  the internal functions that it calls:
  - An HLR states one outcome: a condition that the caller sees and the
    response to it, which names every output of that outcome: the value
    returned, the error code stored for a process, the error reported to
    the health monitor (in the same HLR when one condition gives them
    together), the object written. "If the partition may not read the
    time-out at `timeout`, `pok_thread_suspend()` shall return
    `EFAULT` without suspending the current process."
  - So each value that a function returns and each error code or error
    that it sets has an HLR of its own: a function that answers yes or
    no has one HLR for each answer (`TRUE` and `FALSE`, 1 and 0), a
    lookup one for a value found and one for none (`NULL`, 0), and a
    command of the monitor one for each message that it prints. An HLR
    that bundles several outcomes is split as an SRQ is: it keeps its
    identifier for the first outcome, and the others get the next free
    numbers of the function.
  - A fixed value is written in code font (`EINVAL`, `NULL`,
    `0xFF`); a computed result is named by its meaning ("the number of
    bytes read", "the address of the first such byte").
  - A new HLR is traced from the SRQs of the behaviour that it states
    and traces to the LLRs that produce its outcome; an LLR may be
    traced from several HLRs (a computed predicate from both answers).
- An LLR states how the function does it, close to its code. It is
  traced from one or more HLRs of the same function, which it lists
  after `Traced From:`. The LLRs are written for the
  tests of DO-178C software level A: each LLR is covered by test cases
  of its own, which together reach every statement, decision and
  condition of the code. So an LLR states one behaviour, a condition and
  the response to it, in terms that a test can observe (the value
  returned, the object written and its value, the function called, its
  arguments and how many times):
  - A branch of the code (an `if`, an `else`, a `case`) with a response
    of its own has an LLR of its own, which names every condition that
    leads to it, each operand of a `&&` or `||` included ("If `is_in` is
    true and `size` is 1, ..."); an "otherwise" is written out ("`size`
    is neither 1 nor 2").
  - A check that stops the software (a fatal error, `unreachable()`)
    has an LLR of its own.
  - Code that compiles to nothing has no LLR and no step in `@design`:
    `assert()` (the requirements and the design describe the code as it
    is built with `NDEBUG`), `(void) x;` for an unused parameter, and an
    empty branch (`else { }`). The case of an empty branch still has an
    LLR, which says what is left as it is, linked to the step of its
    `if`: a test of the condition being false needs it.
  - Code under a feature that is not a feature of the kernel doesn't
    exist for the requirements: it has no SRQ, HLR or LLR and no step in
    `@design`, and no requirement or design mentions it. The features of
    the kernel are the list `JETOS_FEATURES` in the `Makefile`: the
    `POK_NEEDS_*` macros that `jetos/kernel/include/config.h` and
    `dependencies.h` define, written out by hand and kept equal to them.
    Code under any other `POK_NEEDS_*` macro (`POK_NEEDS_NETWORKING`,
    `POK_NEEDS_INSTRUMENTATION`, `POK_NEEDS_IO`, ..., and the debug
    option `POK_NEEDS_WAIT_FOR_GDB` that an example adds with `-D`), and
    the `#else` of a feature that is always built, is outside the
    requirements. A function all of whose code is such has `None.` in
    `@hlr`, `@llr` and `@design`. The kernel and boards documents show
    only the code of the features of the kernel (their Doxyfiles
    predefine `JETOS_FEATURES`). `make docs-trace` accepts `None.`,
    alone, in all three fields and lists the function as outside the
    requirements; it doesn't check that the function is not compiled
    (a review does). The list is used only for the documents: it doesn't change
    how the kernel is built. The libraries follow the same rule with their own
    features, the list `LIBS_FEATURES` in the `Makefile` (those that
    `jetos/libs/include/config.h` and `jetos/libs/include/core/dependencies.h`
    define), and their documents show only the code of these features. `libc`
    and `libm` have requirements, as the kernel has, and a function of theirs
    that no configuration compiles has `None.` in all three fields. The other
    libraries have no requirements: a function of theirs that no configuration
    compiles (`pok_time_get()`, `pok_time_compute_deadline()`, ...) has
    `None.` in `@design`.
  - A loop is one LLR (its tests take no, one and several rounds); the
    branches inside it have theirs.
  - Code without branches is one LLR that states every call and every
    value stored, or several if it does unrelated things.
  - A lookup (a `switch` or a chain of `if`s that gives each key its
    value in the same way) is one LLR that lists the keys and their
    values; what it does for another key is another LLR.
- Every HLR has at least one LLR.
- Every step of `@design` is linked to the LLRs that it implements,
  with `@llrref{LLRQ_...}` at the end of the step (several separated by
  commas). A step inside an `if`, a loop or a `switch` is linked to the
  LLRs of the steps that enclose it too, so a link on the step of a loop
  covers every step inside it; such a step adds its own links only where
  they are more precise. Every LLR is linked to at least one step, so
  that the trace from the code to the LLRs goes both ways.
- The `Traces To:` field of each SRQ lists, by hand, the HLRs that are
  traced from it, and the `@traces_to{...}` of each HLR its LLRs, so that
  the trace goes both ways: SRQ to HLR in the requirements document,
  HLR to SRQ, HLR to LLR and LLR to HLR in the function
  documentation.
- Every function that is compiled (with the features of the kernel,
  `JETOS_FEATURES`, and for `libc` and `libm` `LIBS_FEATURES`) has HLRs and
  LLRs; a function that is not compiled has none. Every SRQ has HLRs, except an
  SRQ that is a constraint on the whole software (the same behaviour on both
  architectures, the coding rules, the licence, the build) and an SRQ that
  declarations alone meet (the types, constants and macros of a header of `libc`
  or `libm`, whose `Traces To:` is `Not applicable: met by the declarations of
  ...`): its `Traces To:` is `Not applicable: ...`, and no HLR is traced from
  it. It is verified by its verification method (analysis, review or
  test) of the whole software.

Identifiers use underscores: `HLRQ_<FILE>_<FUNCTION>_<NN>` and
`LLRQ_<FILE>_<FUNCTION>_<NN>`, where `<FILE>` is the name of the C file
without `.c` and `<FUNCTION>` the name of the function, both in
capitals, and `<NN>` numbers the HLRs (and the LLRs) of the function
from 01 (`HLRQ_TIME_POK_CLOCK_GETTIME_01` for `pok_clock_gettime()` in
`jetos/kernel/core/time.c`). A file and a function whose names are the same
on both architectures (`ja_space_switch()` in
`jetos/csps/x86_64/src/space.c` and `jetos/csps/arm64/src/space.c`) have the
architecture after the name of the file:
`HLRQ_SPACE_X86_64_JA_SPACE_SWITCH_01` and
`HLRQ_SPACE_ARM64_JA_SPACE_SWITCH_01`; the code that is the same on
both is in `jetos/csps/common/src` (`hypervisor/csps/common/src`), with one
identifier (`HLRQ_SPACE_JA_USTACK_ALLOC_01`). The identifiers of the functions
of `libc` and `libm` have the name of their library first:
`HLRQ_LIBC_<FILE>_<FUNCTION>_<NN>` and `HLRQ_LIBM_<FILE>_<FUNCTION>_<NN>`
(`LLRQ_LIBC_...`, `LLRQ_LIBM_...`), as `HLRQ_LIBC_STRLEN_STRLEN_01` for
`strlen()` in `jetos/libs/libc/string/strlen.c`, which
`jetos/kernel/core/strlen.c` (`HLRQ_STRLEN_STRLEN_01`) would otherwise repeat.
An identifier changes only with the name of its function or file (and then in
the `Traces To:` of its SRQs too), and the number of a removed requirement is
not used again.

`make docs-trace` (also run by `make docs`) checks the trace with
`misc/scripts/check_source/trace.py` (Python 3, on the host), which reads
from the Doxyfiles which files are in which document, and fails if a file of
the code is in no document or in two of the same kind, an
identifier is defined twice, an SRQ, an HLR or an LLR doesn't have exactly
one "shall" in its statement, an SRQ has no `Traces To:` field, an HLR
is traced from no SRQ or from one that doesn't exist or belongs to
another program, an identifier of `libc` or `libm` lacks the name of
its library, an LLR is traced from no HLR or from an HLR of another
function, an LLR has `Traces To:`, an HLR has no LLR, the `Traces To:`
of an HLR and the `Traced From:` of its LLRs disagree, a step of
`@design` is linked to no LLR (by itself or by a step that encloses it)
or to an LLR of another function, an LLR is linked to no step, the
`Traces To:` fields of the SRQs and the HLRs disagree, an SRQ that is
`Not applicable` has HLRs, `None.` is not alone in each of `@hlr`, `@llr`
and `@design` of a function, a trace list (`@traced_from{...}`,
`@traces_to{...}`) is not closed or holds a word that is not a requirement
identifier, a requirement has a link such as `@llrref{...}` in its text, the
type of a `@row` has unbalanced parentheses (a comma not
written `\,`), the fields of a function header are not in their order or
lack `@description`, `@hlr` or `@llr` (the SRD and the SDD leave out
fields by their place), or a function has no requirements or an SRQ no
HLRs. It
writes the counts, the errors, the functions without requirements, the
functions outside the requirements (`None.`, not compiled) and the SRQs
without HLRs to `build/docs/trace/trace.txt`.
`make docs-trace TRACE_STRICT=0` (the option `--no-strict` of `trace.py`) only
reports the last two (for work in progress).

## FACE conformance

The FACE Technical Standard 3.2 says what an operating system has to give to
portable software of an aircraft. JetOS is to meet it for two profiles, the
Security Profile and the Safety Base Sub-profile. It has no FACE certificate.

The book `jetos/kernel/docs/FACE_Conformance.xml`, with its chapters in `FACE/`,
shows how far JetOS is. The official Conformance Verification Matrix (3.2c) has
166 rows for an operating system. For each one, the book gives the state (met,
partly, open) for both profiles, and what shows it: requirements, tests,
elements of `config.xml`.

    make docs-FACE_Conformance   # build/docs/FACE_Conformance.pdf
    make docs-trace              # check the matrix, and count its rows

The numbers of the rows, such as F-22, come from the official matrix: it cuts
chapter 4 of the standard (F) and its approved corrections (AC) into rows, and
numbers them in the order of the text. In the PDF, a number with F is a link to
its page of the standard, and one with AC a link to the list of the corrections.
The PDF of the standard needs a login, so the link opens the web page from which
it can be downloaded. With the address of a copy, a browser opens the copy at
the page:

    make docs-FACE_Conformance \
        FACE_STANDARD=file://$HOME/FACE_Technical_Standard_Edition_3.2.pdf

A change that meets another row, or that changes what shows a row, also changes
`FACE/matrix.xml`. `make docs-trace` reports an error if a row is missing or is
there twice, if it has no page of the standard, if nothing shows that a row is
met, and if a requirement or a test that a row names doesn't exist
(`misc/scripts/check_source/face_matrix.py`).

The standard, the official matrix and the FACE Conformance Test Suite belong to
The Open Group: no text and no file of them goes into the repository. The book
has the numbers of the rows, and says in our own words what they are about.

## Function documentation

The documented code is that of `hypervisor` and of the directories
`kernel`, `csps`, `bsps`, `libs` (with the third-party `libm`) and
`syspart` of `jetos`. Every C function in it has a Doxygen header right
before its definition, except the `static inline` functions defined in
headers, which have a plain comment and aren't documented. `make docs` turns
the headers into two documents per component, its Software Requirements
Document (SRD), `<component>_SRD.pdf`, and its Software Design Document
(SDD), `<component>_SDD.pdf`, with Doxygen and LaTeX in the build image
(`misc/docker/Dockerfile`, which builds Doxygen 1.18 from its source
release). All documents are in `build/docs`:

| Component | Documents | Contents |
|-----------|-----------|----------|
| `kernel` | `kernel_SRD.pdf`, `kernel_SDD.pdf` | the kernel proper (`jetos/kernel`) |
| `csp_x86_64`, `csp_arm64`, `csp_common` | `csp_x86_64_SRD.pdf`, ... | its CPU support packages (`jetos/csps`) |
| `bsp_x86_64-qemu`, `bsp_arm64-qemu` | `bsp_x86_64-qemu_SRD.pdf`, ... | its board support packages (`jetos/bsps`) |
| `libface`, `libarinc653`, `libcore`, `libc`, `libm` | `libface_SRD.pdf`, ... | the libraries of the partitions (`jetos/libs`), each with its headers in `jetos/libs/include` |
| `syspart` | `syspart_SRD.pdf`, `syspart_SDD.pdf` | the drivers and network components (`jetos/syspart`) |
| `hypervisor` | `hypervisor_SRD.pdf`, `hypervisor_SDD.pdf` | the hypervisor proper (`hypervisor/core`, `hypervisor/include`) |
| `hv_csp_x86_64`, `hv_csp_arm64`, `hv_csp_common` | `hv_csp_x86_64_SRD.pdf`, ... | its CPU support packages (`hypervisor/csps`) |
| `hv_bsp_x86_64-qemu`, `hv_bsp_arm64-qemu` | `hv_bsp_x86_64-qemu_SRD.pdf`, ... | its board support packages (`hypervisor/bsps`) |

The files that the hypervisor shares with JetOS (see "Source tree") are in
the documents of both.

A routine written in assembly (the `.S` files of `jetos/csps`,
`hypervisor/csps` and `jetos/libs/libc`) has its header in its `.S`
file, followed by its prototype under `#ifdef __DOXYGEN__` and its code
under `#else` (up to `#endif`); a local routine has a `static`
prototype, and the entries that an assembler macro makes for several
vectors are documented as one routine, which names them. Doxygen reads
the `.S` files as C (`EXTENSION_MAPPING` in `misc/configs/docs/Doxyfile.common`)
with `__DOXYGEN__` defined, so that it finds each header before a
declaration, and `make docs-trace` reads them as it reads the C files.
The parameters name the registers that hold them, the HLRs state the
registers and the state that the caller sees, and the `@design`
describes each instruction, in its order (a run of loads or stores of
the same kind may be one step, "Store each pair `xn` and `xn+1`, n even
from 0 to 28, ..."), with the phrases of `@design` (below) and "Push
`r`.", "Pop `r`.", "Store `r` at ...", "Load `r` from ...", "Read
`sysreg` into `r`.", "Write `r` to `sysreg`.", "Jump to `f()`.", "Branch
to `f()`." and "Execute `insn`.". The constants of the code are macros
of a header that the `.S` file includes, whose C declarations are under
`#ifndef __ASSEMBLER__` (the assembler takes the `U` and `UL` suffixes).
Each routine, and each object among the code, has its type and its size
(`.type`, `.size`), so that every byte of the code belongs to one (see "The
machine code"); on arm64, `.ltorg` puts the constants of a routine
(`ldr x0, =symbol`) behind it, before its `.size`.

The two documents of a component are made from the same headers. The SRD
has the chapters "File Index" and "Functions": each C file with its
description and the list of its functions, and each function with its
title, its signature, its "Description:", "Parameters:" and "High Level
Requirements:" fields, whose requirements have no bullets and start
where the text of the other fields does, with their "Traced From:" and
"Traces To:" and the lists of these shifted right, under the requirement
they belong to, and an empty line before "Traced From:". The functions of
`jetos/syspart`, and those of `libface`, `libarinc653` and `libcore`, have no
high level requirements (the field shows "None."): their SRDs give the
description and the parameters of each function. The SDD is the whole
documentation without the high level requirements, with the low level
requirements set as the SRD sets its high level ones. The configurations of a
component, `Doxyfile.<component>_SRD` and `Doxyfile.<component>_SDD` in its
directory `docs/`, include `misc/configs/docs/Doxyfile.srd` or `Doxyfile.sdd`,
which redefine some fields with Doxygen's `\internal`, whose text Doxygen leaves
out up to `\endinternal` or up to the end of the comment (an `\internal` in that
text is left out with it). In the SRD, `@return`, `@globals` and `@locals` start
the text left out, `@hlr` ends it, and `@llr` leaves out the rest of the header;
in the SDD, `@hlr` starts the text left out and `@llr` ends it. So the fields of
a header are in their order (below), with `@description`, `@hlr` and `@llr`,
which `make docs-trace` checks. The SRD reads only the C files, so it has no
types and no macros (they are defined in headers). An HLR links its LLRs to the
SDD and an LLR its HLRs to the SRD (see "Requirements traceability").

    make docs                    # build all documents
    make docs-<name>             # build build/docs/<name>.pdf only
                                 # (e.g. make docs-kernel_SRD)
    make docs-<component>        # build both documents of a component
                                 # (e.g. make docs-kernel)
    make clean-docs              # remove build/docs (make clean does it
                                 # too)

The build image has Doxygen 1.18 (older versions put a table before its
heading). It reads the headers as they are, in its own syntax (Markdown lists)
and with the commands of "Commands". Each document has its configuration,
`Doxyfile.<name>` in a directory `docs/` (its name, its input and its output
directory), which includes the settings they share,
`misc/configs/docs/Doxyfile.common` (the aliases and the LaTeX style). `make
docs` shows Doxygen's progress (`QUIET = NO`); Doxygen fails on any warning
about the headers (`WARN_AS_ERROR`) and shows the warnings again at its end
(they are in `build/docs/<name>/warnings.log`). The LaTeX output becomes the PDF
with the Makefile that Doxygen writes with it (its output is in
`build/docs/<name>/latex.log`). For each document, `make docs` prints the number
of overfull lines, which a change should leave at 0.

A document (except an SRD, which has only the first and the last) has
these chapters:
- "File Index": the C files of the component.
- "Data Structures": every type, each in a section of the chapter: the
  structs and unions, then the typedefs, then the enums. The section of a
  struct or union is titled by the type's name without "struct" (a type
  defined by its tag, such as `struct jet_context` with the typedef
  `jet_context_t` elsewhere, is titled by its tag) and has its
  description and the table of its fields (Name, Type, Description).
  Doxygen writes that table only for a "simple" struct, whose every field
  (type, name and parameters) fits in 60 characters; for the others it
  writes the list of the fields and a section for each (a function
  pointer field gets a typedef, so that it fits).
- "Macro Definitions": the summary of the macros (with the groups of
  constants), then every macro, each in a section of the chapter.
- "Functions": each C file's description, the summary of its functions
  (with links to their sections), and its functions.

Header files aren't documented as files: they have no `@file` comment, so
that Doxygen doesn't document them (nor their `static inline` functions);
their types and macros are in "Data Structures" and "Macro Definitions".

The types and macros are gathered by two Doxygen groups
(`misc/configs/docs/groups.dox`), which the aliases `typename` and `macroname`
add them to (`\ingroup`): no header names the group. The layout file
`misc/configs/docs/DoxygenLayout.xml` leaves the types out of the summary of
their group (the macros and their groups of constants stay in it). The chapters
are arranged by the LaTeX style (`EXTRA_PACKAGES` in
`misc/configs/docs/Doxyfile.common`), not by Doxygen, whose own chapters are
"Topic Index", "Topic Documentation" (with the groups) and "File
Documentation": the style leaves out the topic index, makes each group a
chapter whose types or macros are its sections (without Doxygen's
"Detailed Description", "Typedef Documentation", ... headings), renames
"File Documentation" "Functions", drops the "struct " of the titles and
puts the columns of the table of the fields in the order Name, Type,
Description. Doxygen writes the `static` and `inline` of a function as
labels after its definition (`[static]`).

The style never breaks a word or a name across lines (no hyphenation,
nor Doxygen's breaks inside names): a line breaks only at a space, or
before the `[` of an array size. A table's columns are sized from its
contents: the name column is as wide as its longest name, the type column
as its types if they fit, and the description takes the rest, ragged
right. A table whose longest name, type word and description word don't
fit side by side is set in a smaller font (`\small`, else
`\footnotesize`). The index is in one column. A code span or string
literal in a header is wrapped only at its spaces, as one span (Doxygen
joins its lines with a space): splitting it into two spans inside a word
shows the word in two parts.

Each field of a header is a heading at the left margin ("Description:",
"Parameters:", ..., "Call Graph:"), with its contents on the next lines,
indented; a blank line separates the fields, and an empty field (High
and Low Level Requirements, until they are given) shows "None.". The
name field (`@funcname`, `@typename`, `@macroname`) isn't shown: the name
is the title of the section.

A header has these fields, in this order:

    /**
     * @funcname pok_clock_gettime
     *
     * @description
     * Stores the current time of a clock at a partition address, in
     * nanoseconds (the clock_gettime syscall): for CLOCK_REALTIME the
     * calendar time (the calendar time at boot plus the system time), for
     * CLOCK_MONOTONIC the system time.
     *
     * @params
     * @table
     * @row{clk_id, clockid_t, [in] The clock.}
     * @row{val, pok_time_t * JET_USER, [out] Partition address of the
     *   result.}
     * @endtable
     *
     * @return EOK, EFAULT (val is not a partition
     *         address) or EINVAL (another clock).
     *
     * @globals
     * None.
     *
     * @locals
     * @table
     * @row{k_val, pok_time_t *, Kernel address of val, or NULL}
     * @endtable
     *
     * @hlr
     * - @hlrid{HLRQ_TIME_POK_CLOCK_GETTIME_01}: For the clock
     *   @p{CLOCK_REALTIME}, @p pok_clock_gettime() shall store at the
     *   partition address @p val the calendar time, in nanoseconds since
     *   the Epoch (the calendar time at the start of the module plus the
     *   system time), and return @p{EOK}.
     *   @traced_from{SRQ_JET_TIME_002}
     *   @traces_to{LLRQ_TIME_POK_CLOCK_GETTIME_02}
     * - ...
     *
     * @llr
     * - @llrid{LLRQ_TIME_POK_CLOCK_GETTIME_02}: If
     *   @p jet_user_to_kernel_typed() returns an address for @p val and
     *   @p clk_id is @p{CLOCK_REALTIME}, @p pok_clock_gettime() shall
     *   write at that address the result of @p jet_boot_calendar_time()
     *   times 1000000000 plus the result of @p jet_system_time(), and
     *   return @p{EOK}.
     *   @traced_from{HLRQ_TIME_POK_CLOCK_GETTIME_01}
     * - ...
     *
     * @design
     * 1. Set @p k_val to @p{jet_user_to_kernel_typed(val)}.
     *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_01},
     *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_02},
     *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_03}
     * 2. If @p k_val is NULL: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_01}
     *    1. Return @p{EFAULT}.
     * 3. Depending on @p{clk_id}: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_02},
     *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_03},
     *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_04}
     *    1. Case @p{CLOCK_REALTIME}: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_02}
     *       1. Set @p{*k_val} to
     *          @p{((pok_time_t) jet_boot_calendar_time() * 1000000000) +}
     *          @p{jet_system_time()}.
     *       2. Leave the switch.
     *    2. Case @p{CLOCK_MONOTONIC}: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_04}
     *       1. Set @p{*k_val} to @p jet_system_time().
     *       2. Leave the switch.
     *    3. Otherwise (default): @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_03}
     *       1. Set @p{*k_val} to @p -1.
     *       2. Return @p{EINVAL}.
     * 4. Return @p{EOK}. @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_02},
     *    @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_04}
     *
     * @calls
     * - jet_user_to_kernel()
     * - ja_boot_calendar_time()
     * - ja_system_time()
     */

The fields:
- `@funcname`: the name (without backticks: the field isn't shown).
- `@description`: what the function does and when it is used.
- `@params`: a table with a row for each parameter, in order (a variadic
  function has a last row `@row{..., ..., <description>}`), left out if
  there is none: `@table`, one `@row{<name>, <type>, <description>}` per
  parameter and `@endtable` (see "Commands"). The type is written as in
  the definition, with spaces around the stars (`const char *`). The
  description starts with the direction:
  `[in]` (a value, or a pointer that the function only reads through),
  `[out]` (a pointer that it writes through before reading, if it reads
  at all), `[in,out]` (a pointer that it reads and writes through). A
  pointer that is only stored, compared or passed on is `[in]` unless what
  it is passed to writes through it.
- `@return`, unless the function returns `void`.
- `@globals`: the file-scope and `extern` objects the function reads or
  writes (also through macros). `@locals`: the objects declared in its
  body (`static` ones too, with `static` in the type, but not temporaries
  declared inside a macro). Each is such a table of the names, types and
  descriptions, or `None.`.
- `@hlr` and `@llr`: the high and low level requirements of the function
  (see "Requirements traceability"), a list with one item per
  requirement. Its identifier opens the item,
  `` - @hlrid{HLRQ_TIME_POK_CLOCK_GETTIME_01}: `` (`@llrid` for an LLR).
  After its text, on lines of their own, `@traced_from{...}` lists its
  parents (the SRQs of an HLR, the HLRs of an LLR) and, for an HLR,
  `@traces_to{...}` its LLRs, the identifiers separated by commas; the
  commands write "Traced From:" and "Traces To:", each with a bulleted
  list, shifted right under the requirement, with an empty line before
  "Traced From:". The commands (`misc/configs/docs/Doxyfile.common`)
  write an identifier in bold code font, in its color: an SRQ dark red,
  an HLR dark green, an LLR magenta. `@hlrid` and `@llrid` also make the
  identifier a named destination of the PDF; the lists link each
  identifier by its prefix, an HLR or LLR to its place in the documents
  of its component (the LLRs of an HLR in its SDD, the HLRs of an LLR in
  its SRD) and an SRQ to the SRQ in its book (`JetOS_SRQs.pdf`,
  `Hypervisor_SRQs.pdf`, ...). The `Traces To:` of an SRQ in its book lists the
  identifiers of its HLRs, one per line, which the SRQ books show one per line,
  in dark green, each a link to the HLR in the SRD of its component (`make`
  finds the document of each HLR from the C file that defines it, see
  `misc/configs/docs/srqs.xsl`); the identifiers in the titles of the SRQs
  (`<phrase role="srq">`) are dark red. The links between documents name a file
  in the same directory, so they work while the PDFs stay together in
  `build/docs/`, in a viewer that follows links to other files (Adobe Acrobat
  Reader, Okular, Evince). Every compiled function of the kernel, the
  hypervisor, libc and libm has both fields (`make docs-trace` checks it); a
  function that is not compiled and the functions of the other components have
  `None.`.
- `@design`: every statement of the code, in words and in its order (see
  below), except the code that compiles to nothing: `assert()` (as with
  `NDEBUG`), `(void) x;` and an empty branch have no step (an `else`
  with an empty body is left out with its "Otherwise:"; a function whose
  body is empty keeps the one step "Do nothing."), and the code under a
  feature that is not a feature of the kernel (see "Requirements
  traceability"). The statements inside an `if`, a loop or a `switch`
  are the nested items of its item; the PDF numbers them 4.1., 4.2.1.,
  ...
  A step ends with the LLRs that it implements,
  `@llrref{LLRQ_TIME_POK_CLOCK_GETTIME_01}` (magenta links to them, see
  "Requirements traceability"), unless a step that encloses it has
  them:

      * 2. If @p k_val is NULL: @llrref{LLRQ_TIME_POK_CLOCK_GETTIME_01}
      *    1. Return @p{EFAULT}.
- `@calls`: the functions the body calls, including through macros, one
  `- name()` per line, without backticks (the PDF sets the list in code
  font), in the order of their first call. A call through a function
  pointer is written `` - `expression()` (indirect) ``, and a name that
  starts with `_` keeps its backticks (`` - `__ieee754_sqrt()` ``: Markdown
  would read `__x__` as bold). Not `__builtin_*` functions; `None.` if
  there is none.

The design describes each statement with these phrases (code in code font,
written `@p x` or `@p{x}` in a header, see "Commands"; `x`, `v` and `f`
standing for the code):
- assignments: "Set `x` to `v`.", "Add `v` to `x`.", "Subtract `v` from
  `x`.", "Multiply `x` by `v`.", "Divide `x` by `v`.", "Set `x` to the
  remainder of its division by `v`.", "Set the bits `v` in `x`.", "Keep
  only the bits `v` of `x`.", "Toggle the bits `v` in `x`.", "Shift `x`
  left by `v` bits.", "Shift `x` right by `v` bits.", "Increment `x`.",
  "Decrement `x`.";
- declarations have no step: the `@locals` table describes the local
  variables; the initialization of a non-static local variable is a "Set
  `x` to `v`." step, a static one's initial value is not a step;
- calls: "Call `f()`.", "Call `f()` with the argument `a`." or "with the
  arguments `a`, `b` and `c`.", followed by ", and store the result in
  `x`." or ", and return its result." when it does; "Call the function
  `p->f` ..." through a pointer; "Evaluate `e`." for another expression;
  "Use the macro `M`." for a macro (`assert()` has no step);
- "Return `v`.", "Return.", "Do nothing." (only for a function with an
  empty body), "Execute the assembly code ...", "Go to the label `L`.",
  "Label `L`:";
- conditions: "If ...:", "Otherwise, if ...:", "Otherwise:", where a
  condition is "`a` is equal to `b`" (is not equal to, is greater than,
  is less than, is greater than or equal to, is less than or equal to),
  "`p` is NULL" (is not NULL), "`c` is true" (is false), "`M(x)` holds"
  for a macro, joined with "and", "or" and "not (...)";
- loops: "While ...:", "Repeat the following while ... (at least once):",
  "Set `i` to `0U`; then while `i` is less than `n`, repeat (after each
  pass: increment `i`):", "Repeat forever:", "Leave the loop.", "Go on
  with the next pass of the loop.";
- `switch`: "Depending on `x`:", "Case `A`:", "Case `A`, and otherwise
  (default):", "Otherwise (default):", "Leave the switch.".

A string literal stays in one code span (a literal longer than a line may
continue in a second span on the next line).

Doxygen reads the text of a header, so some characters are escaped:
- `%` before a letter, `_` or `'` is written `%%` (Doxygen drops a `%`
  there), in code (`` `"%%u CPUs\n"` `` shows `"%u CPUs\n"`) and in
  text, but not between double quotes in text, where Doxygen leaves the
  text as it is (`formats such as "%c"`).
- `#` before a word, in text outside code and double quotes, is written
  `\#` (`\#VMEXIT`).
- A name that starts with `__` is in code font (Markdown would make
  `__x__` bold).
- Code that contains `\"` is written as `<tt>`, where Doxygen reads
  commands: `\`, `@`, `#` and `%` are escaped with `\`, `"` is `&quot;`,
  and `<`, `>`, `&` are `&lt;`, `&gt;`, `&amp;`.
- In the description of `@row{...}`, `|` needs no escape
  (a cell of a Markdown table would need `\|`).

Other rules:
- Every line of a header is at most 80 columns (`@row{...}` goes on over
  several lines, see "Commands").
- A header has no `/*` or `//` in it (MISRA Rule 3.1).
- A C file has a `/** @file ... */` comment: Doxygen documents a C
  function only if its file is documented. A header has none (its types
  and macros are documented through the groups). Other comments are plain
  comments (`/*`), so that the PDF has only the C files, their functions,
  and the types and macros.
- Doxygen reads every C file and header that the Doxyfile of a document names
  (`INPUT`).
- In a header, the function declarations (prototypes) are hidden from Doxygen
  between `/** @prototypes */` and `/** @endprototypes */` (the aliases of
  `\cond` and `\endcond`), one pair around each run of declarations: a function
  is documented at its definition only. An `extern` declaration is no exception:
  Doxygen reads declarations whether or not they have a comment. Doxygen would
  document each declared function a second time, in the header's section, and
  would merge the documentation of every definition of a function defined more
  than once (one per architecture) into each of them. A function that appears in
  a header's section without being defined there, or with two `Description:`
  fields, is the sign of a declaration that isn't hidden. Doxygen acts on
  `\cond` and `\endcond`, and on these commands, in any comment, a plain
  `/* */` one too: no comment names them in its text.
- The syscall functions of `syscall_map_arinc.h` are `static inline` functions
  of a header: they have a plain comment.

### Commands

The headers are written with commands that `misc/configs/docs/Doxyfile.common`
defines as Doxygen aliases, each command with `@` (Doxygen accepts `@` as
well as `\`). They replace longer forms, which Doxygen and `make
docs-trace` still accept but which the headers no longer use:

| Command | Replaces |
|---------|----------|
| `@p{code}` | `` `code` ``, anywhere: `@p{CONSBUFSIZE}`, `@p{cons.buf[cons.wpos]}` |
| `@p word` | `` `word` `` for a call `f()`, a local variable, a member `a.b` or a decimal number (Doxygen's own `\p`, see below) |
| `@table`, `@row{name, type, description}`, ..., `@endtable` | the Markdown table of `@params`, `@globals` or `@locals` (Name, Type, Description) |
| `@params_macro`, `@row{name, @d{description}}`, ..., `@endtable` | `@params` and the Markdown table of a macro's parameters (Name, Description) |
| `@traced_from{ID, ...}` | `<br>Traced From:` and the list of `\srqref{ID}` or `\hlrref{ID}` |
| `@traces_to{ID, ...}` | the empty line, `Traces To:` and the list of `\llrref{ID}` |
| `@hlrid{ID}`, `@llrid{ID}`, `@llrref{ID}` | `\hlrid{ID}`, `\llrid{ID}`, `\llrref{ID}` |
| `@funcname name`, `@typename name`, `@macroname name` | the name in backticks (the name isn't shown) |
| `- name()` in `@calls` | `` - `name()` `` |

For example, parts of the header of `cons_intr()`:

     * @globals
     * @table
     * @row{cons, cons_buffer_t, The ring buffer of input characters}
     * @endtable
     ...
     * @hlr
     * - @hlrid{HLRQ_CONSOLE_CONS_INTR_01}: @p cons_intr() shall move the
     *   characters that have arrived on the main console, except NUL
     *   characters, into the input ring buffer.
     *   @traced_from{SRQ_JET_CONS_004}
     *   @traces_to{LLRQ_CONSOLE_CONS_INTR_01, LLRQ_CONSOLE_CONS_INTR_02,
     *     LLRQ_CONSOLE_CONS_INTR_03, LLRQ_CONSOLE_CONS_INTR_04}
     ...
     * @calls
     * - serial_proc_data()

The rules:
- `@p{...}` is a code span, with its escapes (see above), and works
  everywhere. `@p word` is Doxygen's own `\p`, for a call `f()` (which it
  links), a local variable or parameter, a member (`cons.wpos`) or a
  decimal number. It takes one word, which ends at a space and at `.`,
  `,`, `|`, `(`, `)`, `[`, `]`, `;` and `?`; anything else right after the
  word becomes part of it (a colon after a name: `@p c:` shows `c:` in
  code font). Unlike a code span, it doesn't link a name to its
  documentation. So `@p{...}` is written for a macro, a type, a constant,
  an enumerator or a global variable (`@p{CONSBUFSIZE}`), a name directly
  before a colon or `'s` (`@p{CONSBUFSIZE}:`), code with spaces, brackets
  or operators (`@p{cons.buf[cons.wpos]}`), a hex number and a name that
  starts with `_`. `@p word` follows a space or `(`, and is followed by a
  space, the end of the line, `.`, `,`, `;`, `)` or `?` (`:` only after a
  call or a number). A line never ends between `@p` and its word.
  `@p{...}` gives back exactly the code span, so it takes any code,
  string literals with `\n` and code with `@` included, except code
  that contains `\,`, `\{` or `\}` (Doxygen unescapes them in the
  argument of a command), `\"` (written as `<tt>`, see above) or one of
  these commands after `\` or `@`: such code stays in backticks.
- `@row`: the name and the type are in code font. The description is
  everything after the second comma, commas and `|` included (no `\|`),
  and may go on over several lines up to the closing brace, so no line of
  a table is longer than 80 columns. It needs no braces of its own
  (Doxygen would print them). A comma in the type is written `\,`
  (`void (*)(int32_t\, int32_t)`), and a brace in the description that
  isn't closed in it `\{` or `\}`. A description has at most 9 commas; a
  row with more stops Doxygen ("Found unexpanded alias"), and `make
  docs-trace` reports a type with unbalanced parentheses (a comma not
  written `\,`) and a row without a description (two arguments, the
  second not `@d{...}`). A table has no empty
  line inside it, and no line of a description starts like a Markdown
  block (`-`, `+`, `*`, `1.`, `#`, `>`, `|`).
- `@params_macro` writes the field "Parameters:" of a macro header and
  the header row of its table (Name, Description); each parameter is a
  `@row{name, @d{description}}` and `@endtable` closes it. The
  description is always written in `@d{...}`, with or without commas:
  Doxygen keeps the commas inside the braces of a command in one
  argument, so the row has two arguments, and `@d{...}` gives back its
  text (a bare `{...}` would not group the commas and would be printed).
  `make docs-trace` reports a row of two arguments whose second is not
  `@d{...}` (a macro row without `@d`, or a function row without its
  description).
- `@traced_from` and `@traces_to` take the identifiers separated by
  commas, over as many lines as needed (the next lines indented by two
  more spaces; an identifier too long for the first line starts the
  next one); each is shown and linked as `\srqref`, `\hlrref` and
  `\llrref` show it, by its prefix (`SRQ_`, `HLRQ_`, `LLRQ_`). An HLR has
  both, in this order; an LLR only `@traced_from`.
- In `@calls`, the style sets each item in typewriter, unless it starts
  with a code span: an indirect call stays `` - `p->f()` (indirect) ``,
  with "(indirect)" in text font, and a name that starts with `_` keeps
  its backticks.

### Code layout

The documented code (see above) is laid out so that each kind of definition
has one place:

- A C file holds `#include` lines, variable definitions (global and
  `static`), function definitions and `MISRA C:2025` deviation comments:
  no macros and no types. The exceptions are what a header shared by
  other files can't hold: the declarations of the file's `static`
  functions, and macros whose names would clash in the other files
  (`jetos/libs/libm/k_tan.c`'s `one` and `T`).
- A header holds extern function prototypes (between `/** @prototypes */`
  and `/** @endprototypes */`), `extern` variable declarations, `static inline`
  functions (with a plain comment, not a Doxygen header), typedefs and
  macros.
- The macros and types that only one C file uses are in an existing
  header of its module: the one that declares its functions, or the
  module's private header (such as `jetos/kernel/core/thread_internal.h`); no
  header is created for them. Those that several files use are in their
  shared header.
- A macro that a function defined and undefined for its own use has a
  name of its own in that header (no `#undef`).
- Structures are typedefs, without a tag: `typedef struct { ... } x_t;`,
  used as `x_t` (never `struct x`). The same goes for unions, and for
  named enums, whose typedef names end with `_e` instead
  (`typedef enum { ... } x_e;`). A function pointer field of a struct has
  a typedef of its own (`typedef void (*x_fn_t)(void);`). The tag stays
  only where it is needed:
  - a struct that refers to itself
    (`typedef struct delayed_event { struct delayed_event *next_event;
    ... } delayed_event_t;`);
  - a type that the rest of the code uses by pointer while its definition
    is elsewhere (one per architecture): a shared header declares
    `typedef struct jet_context jet_context_t;` and each architecture
    defines `struct jet_context { ... };`;
  - the structures that POSIX defines with a tag (`struct tm`,
    `struct timespec`, `struct lconv`).

### Types

Every type that the documented code defines at file scope (struct, union,
enum and typedef) has a header too, right before its definition, and each of
its members (fields and enumerators) has a comment, from which Doxygen makes
the table of the fields (Name, Type, Description) or of the enumerators:

    /**
     * @typename delayed_event_t
     *
     * @description
     * Event which should occure at a specific time point. It is in a queue
     * of delayed events (delayed_event_queue_t) while it waits for its
     * time.
     */
    typedef struct delayed_event {
        struct delayed_event* next_event; /**< The next event in the queue. */
        /** NULL if event is not in the event queue (else the address of the
         * pointer to this event: the previous event's next_event or the
         * queue's first_event). */
        struct delayed_event** pprev_event;
        pok_time_t timepoint; /**< The time when the event happens. */
        ...
    } delayed_event_t;

- `@typename` is the name of the type: the typedef's name (of a struct,
  union or enum, or of any other type: a scalar, a pointer, a function
  pointer), or `struct <tag>` for a structure that keeps its tag without
  a typedef (POSIX). Doxygen documents a typedef of a struct as the
  struct, under the typedef's name.
- `@description` says what the type represents and where it is used (a
  plain comment that described it goes there); for a function pointer
  type, it also describes the parameters and the return value. Doxygen
  shows the definition of a typedef itself.
- Every field and enumerator has a comment: `/**< ... */` after it, or
  `/** ... */` before it when the comment doesn't fit after it in 80
  columns. A member without one is left out of the PDF. A plain comment
  that described a member becomes its comment.
- A member whose type is an anonymous struct or union
  (`struct { ... } name;`) has its comment after it (`} name; /**< ...
  */`): a comment before it would document the anonymous type. Doxygen
  doesn't show the members of an anonymous type, so the member's comment
  describes them, and they keep plain comments.
- The escapes of the function headers apply to the comments too
  (`@name` would be read as a command: a name is written in code, as
  `` `name` ``; `<word>` would be read as an HTML tag: it is written in
  code too).
- A type that a library defines under the same name for each architecture
  (in `x86_64/` and `arm64/`) has one header, at its x86_64 definition,
  which describes both definitions; the member comments of both start with
  `x86_64:` or `arm64:`. Doxygen keeps one type per name: it shows such a
  type once, with the fields of both. The packages of an architecture or of
  a board have documents of their own, so there each definition has its
  header.
- A type that the code uses by pointer while each architecture defines
  it (`typedef struct jet_context jet_context_t;` in a shared header,
  `struct jet_context { ... };` in each architecture) is titled by its
  tag (`struct jet_context`) in the document; its header names the
  typedef.

### Macros

Every macro defined in a header has a header too, except the include
guards:

    /**
     * @macroname ARRAY_SIZE
     *
     * @description
     * Return number of elements in the array: a size_t constant expression.
     *
     * @params_macro
     * @row{arr, @d{The array.}}
     * @endtable
     */
    #define ARRAY_SIZE(arr) (sizeof(arr) / sizeof((arr)[0]))

- `@description` says what the macro stands for; for a function-like
  macro, what it evaluates to (or does).
- A function-like macro has `@params_macro`, the table of its parameters
  in order (Name, Description): one `@row{<name>, @d{<description>}}`
  per parameter, then `@endtable` (see "Commands").
- A list of related constants (error codes, bits, register fields) is a
  group: a comment with `@name`, the group's title and its description
  opens it, and `/** @} */` closes it; each constant in it has its own
  header. Doxygen shows the group, with its description, in the summary
  of the file's section:

      /**
       * @name Error bits of a thread
       * The bits of pok_thread_error_bits_t: the sources of the errors
       * signalled for a thread.
       * @{
       */

      /**
       * @macroname POK_THREAD_ERROR_BIT_SYNC
       *
       * @description
       * Synchronous error has been generated for thread.
       */
      #define POK_THREAD_ERROR_BIT_SYNC 1U
      ...

      /** @} */

- A macro defined differently for each configuration (in the branches of
  an `#if`) has a header in each branch; the document shows the one of
  the configuration that Doxygen reads (`PREDEFINED`: the features of
  the kernel, `JETOS_FEATURES` in the `Makefile`, for the documents of the
  kernel and of its packages; those of the libraries, `LIBS_FEATURES`, for their
  documents; all `POK_NEEDS_*` macros, in `misc/configs/docs/Doxyfile.common`,
  for the others).
- A macro that a library defines under the same name for each architecture (in
  `x86_64/` and `arm64/`) has one header, at its x86_64 definition, which says
  what both are; the arm64 one has a plain comment pointing to it (Doxygen would
  merge their documentation). The packages of an architecture or of a board have
  documents of their own, so there each has its header. A macro that several
  files use is defined once, in their shared header.

The tables are long tables that start at the indentation of their section
and may continue on the next page, with their header row repeated; their
LaTeX style, with the rest of the documents', is in
`misc/configs/docs/Doxyfile.common` (`EXTRA_PACKAGES`).

## MISRA C:2025

JetOS (the kernel with its CPU and board support packages, the libraries,
syspart) and the hypervisor follow MISRA C:2025. Where a guideline can't be
followed, a comment that starts with `MISRA C:2025` names it and gives the
reason:

    grep -rn "MISRA C:2025" jetos hypervisor misc
