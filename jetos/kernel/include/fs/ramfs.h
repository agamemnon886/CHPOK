/*
 * Copyright (C) 2027 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 * A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
 * HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
 * SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
 * LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
 * DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
 * THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
 * OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

/*
	The file system in RAM (jetos/kernel/fs/ramfs.c): what it keeps for each
	volume. The configuration decides how large the tables are, and
	deployment.c has them.
*/

#ifndef JET_KERNEL_FS_RAMFS_H
#define JET_KERNEL_FS_RAMFS_H

#include <fs/volume.h>

/**
 * @macroname JET_RAMFS_BLOCK
 *
 * @description
 * The size of a block, in bytes: 1 KiB. The memory of a volume is divided into
 * blocks, and each one belongs to one file at most. Preemption is disabled
 * while two of them are copied, so they are short.
 */
#define JET_RAMFS_BLOCK 1024U

/**
 * @macroname JET_RAMFS_NONE
 *
 * @description
 * The number of no block, and of no file.
 */
#define JET_RAMFS_NONE UINT32_MAX

/**
 * @macroname JET_RAMFS_GENERATION_SHIFT
 *
 * @description
 * Where the generation is in the number of a file: in its upper 32 bits. The
 * lower ones have the place in the table of the files.
 */
#define JET_RAMFS_GENERATION_SHIFT 32U

/**
 * @macroname JET_RAMFS_ROOT
 *
 * @description
 * The place of the root directory in the table of the files.
 */
#define JET_RAMFS_ROOT 0U

/**
 * @macroname JET_RAMFS_ROOT_MODE
 *
 * @description
 * The permission bits of the root directory: everybody may do everything, 777
 * as an octal number.
 */
#define JET_RAMFS_ROOT_MODE 0x1ffU

/**
 * @typename jet_ramfs_chain_t
 *
 * @description
 * Blocks that follow each other.
 */
typedef struct {
    uint32_t first; /**< The first one. */
    uint32_t last; /**< The last one. */
    uint32_t count; /**< How many they are. If 0, the others don't count. */
} jet_ramfs_chain_t;

/**
 * @typename jet_ramfs_file_t
 *
 * @description
 * A file or a directory. It exists as long as it has a name or somebody has it
 * open.
 */
typedef struct {
    jet_file_kind_e kind; /**< What it is. JET_FILE_NONE: the place is free. */
    /** How many files had this place before. */
    uint32_t generation;
    uint32_t mode; /**< Its permission bits. */
    uint32_t links; /**< How many names it has. */
    uint32_t nopen; /**< How often it is open, in all partitions together. */
    /**
     * Of a directory: the place of the one that it is in. Of a free place: the
     * next free one, or JET_RAMFS_NONE.
     */
    uint32_t parent;
    uint32_t entries; /**< Of a directory: how many names are in it. */
    /** Another number after each change of its contents. */
    uint32_t version;
    /**
     * Another number after each change of the chain of its blocks that isn't
     * only a longer end.
     */
    uint32_t chain;
    jet_ramfs_chain_t blocks; /**< Its blocks: as many as its size needs. */
    uint64_t size; /**< Its size, in bytes. */
    pok_time_t accessed; /**< When somebody read it last. */
    pok_time_t modified; /**< When its contents changed last. */
    pok_time_t changed; /**< When the contents, names or mode changed last. */
} jet_ramfs_file_t;

/**
 * @typename jet_ramfs_name_t
 *
 * @description
 * A name in a directory.
 */
typedef struct {
    /**
     * The place of the directory. If the name is free: the next free one, or
     * JET_RAMFS_NONE.
     */
    uint32_t directory;
    /** The place of the file. JET_RAMFS_NONE: the name is free. */
    uint32_t file;
    char name[JET_FILE_NAME_MAX + 1U]; /**< The name. It ends with a NUL. */
} jet_ramfs_name_t;

/**
 * @typename jet_ramfs_t
 *
 * @description
 * A volume in RAM. Each change is made with preemption disabled. Two things
 * take longer, run without that, and are checked afterwards: the search for a
 * name (scan_names() in ramfs.c) and the way along the blocks of a file
 * (go_to()).
 */
typedef struct {
    jet_ramfs_file_t* files; /**< The files. The first is the root directory. */
    uint32_t nfiles; /**< How many places these are. */
    uint32_t free_file; /**< The first free place, or JET_RAMFS_NONE. */
    jet_ramfs_name_t* names; /**< The names, without one for the root. */
    uint32_t nnames; /**< How many places these are. */
    uint32_t free_name; /**< The first free place, or JET_RAMFS_NONE. */
    uint32_t version; /**< Another number after each change of the names. */
    /** For each block the one that follows it, or JET_RAMFS_NONE. */
    uint32_t* next;
    uint32_t nblocks; /**< How many blocks there are. */
    uint32_t free; /**< The first free block, or JET_RAMFS_NONE. */
    /** The blocks of a change that nobody sees yet. */
    jet_ramfs_chain_t pending;
    uint32_t serial; /**< The number of this change. */
} jet_ramfs_t;

/**
 * @typename jet_ramfs_place_t
 *
 * @description
 * Where a path leads to: a name in a directory, whether it exists or not.
 */
typedef struct {
    uint64_t directory; /**< The number of the directory. */
    /** The name, which ends with a NUL. Empty: the directory itself. */
    char name[JET_FILE_NAME_MAX + 1U];
} jet_ramfs_place_t;

/**
 * @typename jet_ramfs_found_t
 *
 * @description
 * What is at a place.
 */
typedef struct {
    uint32_t version; /**< In which state of the names it was found. */
    /**
     * The place of the name in its table. JET_RAMFS_NONE: there is none, or it
     * is the directory itself.
     */
    uint32_t name;
    /** The place of the file in its table. JET_RAMFS_NONE: there is none. */
    uint32_t file;
} jet_ramfs_found_t;

/**
 * @typename jet_ramfs_change_t
 *
 * @description
 * A change of the contents of a file, until everybody sees it.
 */
typedef struct {
    uint64_t offset; /**< Where the new data begin in the file. */
    uint64_t end; /**< Where they end. */
    pok_bool_t is_at_end; /**< Whether they begin at the end of the file. */
    uint64_t size; /**< The size of the file before. */
    uint32_t nblocks; /**< How many blocks the file had before. */
    /** The number of the change. The volume has it until another one begins. */
    uint32_t serial;
    uint32_t from; /**< Which block of the file is the first new one. */
    uint32_t count; /**< How many new blocks there are. */
    uint32_t old_before; /**< The block in front of the first new one. */
    uint32_t old_first; /**< The first block whose place a new one takes. */
    uint32_t old_last; /**< The last such block. */
    uint32_t new_before; /**< The block in front of the last new one. */
} jet_ramfs_change_t;

/* The functions of this file system. */
extern const jet_file_system_t jet_ramfs;

#endif /* JET_KERNEL_FS_RAMFS_H */
