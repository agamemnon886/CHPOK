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
	What the kernel and the libraries tell each other about the files on the
	volumes (jetos/kernel/fs). jetos/libs/include/uapi has a link to this
	header.
*/

#ifndef JET_UAPI_FILE_TYPES_H
#define JET_UAPI_FILE_TYPES_H

#include <uapi/types.h>

/**
 * @macroname JET_FILE_NAME_MAX
 *
 * @description
 * The most bytes of the name of a file or of a directory, without the NUL: as
 * many as ARINC 653 allows.
 */
#define JET_FILE_NAME_MAX 63U

/**
 * @macroname JET_FILE_PATH_MAX
 *
 * @description
 * The most bytes of a path in a volume. With a NUL, it has the 1024 bytes that
 * XSI asks for (_XOPEN_PATH_MAX).
 */
#define JET_FILE_PATH_MAX 1023U

/**
 * @macroname JET_FILES_OPEN_MAX
 *
 * @description
 * The most files that a partition can have open at the same time: as many as
 * its descriptors (OPEN_MAX of <limits.h>).
 */
#define JET_FILES_OPEN_MAX 32U

/**
 * @name Flags of jet_file_open()
 * How a partition opens a file.
 * @{
 */

/**
 * @macroname JET_FILE_READ
 *
 * @description
 * For reading.
 */
#define JET_FILE_READ 0x1U

/**
 * @macroname JET_FILE_WRITE
 *
 * @description
 * For writing.
 */
#define JET_FILE_WRITE 0x2U

/**
 * @macroname JET_FILE_CREATE
 *
 * @description
 * A file that doesn't exist is created.
 */
#define JET_FILE_CREATE 0x4U

/**
 * @macroname JET_FILE_EXCLUSIVE
 *
 * @description
 * With JET_FILE_CREATE: a file that exists is an error.
 */
#define JET_FILE_EXCLUSIVE 0x8U

/**
 * @macroname JET_FILE_TRUNCATE
 *
 * @description
 * A file that exists loses its contents.
 */
#define JET_FILE_TRUNCATE 0x10U

/**
 * @macroname JET_FILE_APPEND
 *
 * @description
 * What is written always goes to the end of the file.
 */
#define JET_FILE_APPEND 0x20U

/** @} */

/**
 * @name Permissions of a file
 * The bits of its mode that the kernel looks at: S_IRUSR, S_IWUSR and S_IXUSR
 * of <sys/stat.h>. All partitions are the same user.
 * @{
 */

/**
 * @macroname JET_FILE_MODE_READ
 *
 * @description
 * The contents can be read.
 */
#define JET_FILE_MODE_READ 0x100U

/**
 * @macroname JET_FILE_MODE_WRITE
 *
 * @description
 * The contents can be changed: those of a directory are its names.
 */
#define JET_FILE_MODE_WRITE 0x80U

/**
 * @macroname JET_FILE_MODE_SEARCH
 *
 * @description
 * A path can lead through the directory.
 */
#define JET_FILE_MODE_SEARCH 0x40U

/**
 * @macroname JET_FILE_MODE_ALL
 *
 * @description
 * All bits of a mode that a file keeps: 7777 as an octal number.
 */
#define JET_FILE_MODE_ALL 0xfffU

/** @} */

/**
 * @typename jet_file_kind_e
 *
 * @description
 * What a file is.
 */
typedef enum {
    JET_FILE_NONE = 0, /**< Nothing: there is no such file. */
    JET_FILE_REGULAR, /**< A file with contents. */
    JET_FILE_DIRECTORY /**< A directory. */
} jet_file_kind_e;

/**
 * @typename jet_volume_status_t
 *
 * @description
 * A volume, as a partition sees it.
 */
typedef struct {
    /** Its name in this partition, which ends with a NUL. */
    char name[JET_FILE_NAME_MAX + 1U];
    uint32_t may_write; /**< 1 if the partition may change it, 0 if not. */
} jet_volume_status_t;

/**
 * @typename jet_file_path_t
 *
 * @description
 * Where a file is: the way from the root directory of a volume to it.
 */
typedef struct {
    /**
     * The address of the path: names, with a slash between two of them. It
     * needs no NUL.
     */
    const char* bytes;
    size_t length; /**< Its length. The path of the root directory has 0. */
    uint32_t volume; /**< The number of the volume in the partition. */
} jet_file_path_t;

/**
 * @typename jet_file_status_t
 *
 * @description
 * What a file is like. Its times are those of the calendar.
 */
typedef struct {
    /** Its number. A file that gets its place later has another one. */
    uint64_t file;
    uint64_t size; /**< Its size, in bytes. */
    pok_time_t accessed; /**< When somebody read it last. */
    pok_time_t modified; /**< When its contents changed last. */
    pok_time_t changed; /**< When the contents, names or mode changed last. */
    jet_file_kind_e kind; /**< What it is. */
    uint32_t mode; /**< Its permission bits. */
    uint32_t links; /**< How many names it has. */
    uint32_t id; /**< From jet_file_open(): the number of the open file. */
} jet_file_status_t;

/**
 * @typename jet_file_part_t
 *
 * @description
 * A part of a file that is read or written.
 */
typedef struct {
    uint64_t offset; /**< Where it begins in the file. */
    size_t size; /**< How many bytes it has. */
} jet_file_part_t;

/**
 * @typename jet_file_entry_t
 *
 * @description
 * A name in a directory.
 */
typedef struct {
    uint64_t file; /**< The number of the file. */
    /** Where the search for the next name begins. 0 is the first place. */
    uint32_t next;
    char name[JET_FILE_NAME_MAX + 1U]; /**< The name, which ends with a NUL. */
} jet_file_entry_t;

#endif /* JET_UAPI_FILE_TYPES_H */
