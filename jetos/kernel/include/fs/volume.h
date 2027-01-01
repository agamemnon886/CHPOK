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
	The volumes with the files of the partitions, and what a file system has
	to provide for them.

	jetos/kernel/fs/volume.c is the same for all file systems: it has the
	system calls, and knows the volumes of the configuration, what each
	partition may do with them, and which files it has open. A file system
	knows what is on a volume. It gives volume.c a table of its functions,
	jet_file_system_t, and volume.c calls nothing else of it. So a new file
	system needs a C file of its own with such a table, and deployment.c has
	to give the table to its volumes. The first one is ramfs.c.

	The functions of a file system are called with preemption enabled. The
	threads of several partitions can be in them at the same time: each file
	system has to keep its data in order itself. But no file is closed while
	another function still works with it.
*/

#ifndef JET_KERNEL_FS_VOLUME_H
#define JET_KERNEL_FS_VOLUME_H

#include <types.h>
#include <common.h>
#include <uapi/file_types.h>

/**
 * @macroname JET_FILE_NUMBER_NONE
 *
 * @description
 * The number of no file.
 */
#define JET_FILE_NUMBER_NONE UINT64_MAX

// A volume (struct jet_volume, below), which the functions get by pointer.
typedef struct jet_volume jet_volume_t;

/**
 * @typename jet_path_t
 *
 * @description
 * A path in a volume that a partition has given, without a slash in front.
 */
typedef struct {
    /**
     * Its address. It is in the memory of the partition, which may change it
     * meanwhile.
     */
    const char* JET_KUSER bytes;
    size_t length; /**< How many bytes it has. */
} jet_path_t;

/**
 * @typename jet_open_state_e
 *
 * @description
 * Whether a partition can use one of its open files.
 */
typedef enum {
    JET_OPEN_FREE = 0, /**< It is none. */
    JET_OPEN_BEGINS, /**< A thread is just opening it. */
    JET_OPEN_READY, /**< It is open. */
    JET_OPEN_ENDS /**< It is closed as soon as nobody uses it any more. */
} jet_open_state_e;

/**
 * @typename jet_file_mark_t
 *
 * @description
 * Where a file system found a part of an open file, so that it finds the next
 * part faster. Only the file system knows what the numbers mean.
 */
typedef struct {
    uint32_t chain; /**< In which state of the file the others are right. */
    uint32_t index; /**< Which block of the file it is. */
    uint32_t before; /**< The block in front of it. */
    uint32_t block; /**< The block itself. */
} jet_file_mark_t;

/**
 * @typename jet_open_file_t
 *
 * @description
 * A file or a directory that a partition has open.
 */
typedef struct {
    jet_open_state_e state; /**< Whether it can be used. */
    uint32_t nusers; /**< How many system calls are using it just now. */
    jet_volume_t* volume; /**< The volume with the file. */
    pok_bool_t may_write; /**< Whether the partition may change the volume. */
    uint32_t flags; /**< How it is open: the flags of jet_file_open(). */
    /**
     * The number of the file. The file system sets it when it has opened the
     * file, and sets it to JET_FILE_NUMBER_NONE when it has closed it.
     */
    uint64_t file;
    jet_file_mark_t mark; /**< Where the file system found the last part. */
} jet_open_file_t;

/**
 * @typename jet_fs_start_fn_t
 *
 * @description
 * Makes a volume ready when the module starts. Its parameter is the volume.
 */
typedef void (*jet_fs_start_fn_t)(jet_volume_t* volume);

/**
 * @typename jet_fs_open_fn_t
 *
 * @description
 * Opens the file or the directory with a path, and creates a file if the flags
 * want it. Its parameters are the open file, whose member file it sets, the
 * path, the mode of a new file and the place for the status. It returns EOK or
 * an error number.
 */
typedef int32_t (*jet_fs_open_fn_t)(jet_open_file_t* open,
    const jet_path_t* path, uint32_t mode,
    jet_file_status_t* JET_KUSER status);

/**
 * @typename jet_fs_close_fn_t
 *
 * @description
 * Closes an open file, its parameter, whose member file it sets to
 * JET_FILE_NUMBER_NONE.
 */
typedef void (*jet_fs_close_fn_t)(jet_open_file_t* open);

/**
 * @typename jet_fs_read_fn_t
 *
 * @description
 * Reads a part of a file. Its parameters are a copy of the open file, the place
 * for the data and the part, whose size it sets to that of the data. It returns
 * EOK or an error number.
 */
typedef int32_t (*jet_fs_read_fn_t)(jet_open_file_t* open,
    char* JET_KUSER data, jet_file_part_t* part);

/**
 * @typename jet_fs_write_fn_t
 *
 * @description
 * Writes a part of a file. Its parameters are a copy of the open file, the data
 * and the part, which it sets to what it has written. It returns EOK or an
 * error number.
 */
typedef int32_t (*jet_fs_write_fn_t)(jet_open_file_t* open,
    const char* JET_KUSER data, jet_file_part_t* part);

/**
 * @typename jet_fs_resize_fn_t
 *
 * @description
 * Gives a file another size. Its parameters are a copy of the open file and the
 * size. It returns EOK or an error number.
 */
typedef int32_t (*jet_fs_resize_fn_t)(jet_open_file_t* open, uint64_t size);

/**
 * @typename jet_fs_sync_fn_t
 *
 * @description
 * Waits until everything that was written to a file is on the device of its
 * volume. Its parameter is a copy of the open file. It returns EOK or an error
 * number.
 */
typedef int32_t (*jet_fs_sync_fn_t)(const jet_open_file_t* open);

/**
 * @typename jet_fs_get_status_fn_t
 *
 * @description
 * Tells what an open file is like. Its parameters are a copy of the open file
 * and the place for the status. It returns EOK or an error number.
 */
typedef int32_t (*jet_fs_get_status_fn_t)(const jet_open_file_t* open,
    jet_file_status_t* JET_KUSER status);

/**
 * @typename jet_fs_read_directory_fn_t
 *
 * @description
 * Gives the next name of an open directory. Its parameters are a copy of the
 * open directory and the entry, whose member next tells where to go on. It
 * returns EOK, ENOENT after the last name, or another error number.
 */
typedef int32_t (*jet_fs_read_directory_fn_t)(const jet_open_file_t* open,
    jet_file_entry_t* entry);

/**
 * @typename jet_fs_find_fn_t
 *
 * @description
 * Tells what the file with a path is like. Its parameters are the volume, the
 * path and the place for the status. It returns EOK or an error number.
 */
typedef int32_t (*jet_fs_find_fn_t)(const jet_volume_t* volume,
    const jet_path_t* path, jet_file_status_t* JET_KUSER status);

/**
 * @typename jet_fs_make_directory_fn_t
 *
 * @description
 * Creates a directory. Its parameters are the volume, the path and the mode. It
 * returns EOK or an error number.
 */
typedef int32_t (*jet_fs_make_directory_fn_t)(const jet_volume_t* volume,
    const jet_path_t* path, uint32_t mode);

/**
 * @typename jet_fs_link_fn_t
 *
 * @description
 * Gives a file one more name. Its parameters are the volume, the path of the
 * file and the path of the new name. It returns EOK or an error number.
 */
typedef int32_t (*jet_fs_link_fn_t)(const jet_volume_t* volume,
    const jet_path_t* from, const jet_path_t* to);

/**
 * @typename jet_fs_remove_fn_t
 *
 * @description
 * Removes the name of a file, or an empty directory. Its parameters are the
 * volume, the path and whether it has to be that of a directory. It returns EOK
 * or an error number.
 */
typedef int32_t (*jet_fs_remove_fn_t)(const jet_volume_t* volume,
    const jet_path_t* path, pok_bool_t is_directory);

/**
 * @typename jet_fs_rename_fn_t
 *
 * @description
 * Gives a file or a directory another path. Its parameters are the volume, the
 * old path and the new one. It returns EOK or an error number.
 */
typedef int32_t (*jet_fs_rename_fn_t)(const jet_volume_t* volume,
    const jet_path_t* from, const jet_path_t* to);

/**
 * @typename jet_file_system_t
 *
 * @description
 * A file system: its functions, none of which may be missing.
 */
typedef struct {
    jet_fs_start_fn_t start; /**< Makes a volume ready. */
    jet_fs_open_fn_t open; /**< Opens a file or a directory. */
    jet_fs_close_fn_t close; /**< Closes it. */
    jet_fs_read_fn_t read; /**< Reads a part of a file. */
    jet_fs_write_fn_t write; /**< Writes a part of a file. */
    jet_fs_resize_fn_t resize; /**< Gives a file another size. */
    jet_fs_sync_fn_t sync; /**< Waits until a file is on its device. */
    jet_fs_get_status_fn_t get_status; /**< Tells what an open file is like. */
    /** Gives the next name of an open directory. */
    jet_fs_read_directory_fn_t read_directory;
    jet_fs_find_fn_t find; /**< Tells what the file with a path is like. */
    jet_fs_make_directory_fn_t make_directory; /**< Creates a directory. */
    jet_fs_link_fn_t link; /**< Gives a file one more name. */
    jet_fs_remove_fn_t remove; /**< Removes a name. */
    jet_fs_rename_fn_t rename; /**< Gives a file another path. */
} jet_file_system_t;

/**
 * @typename jet_volume_t
 *
 * @description
 * A volume of the configuration (@p{<Volume>}).
 */
struct jet_volume {
    const jet_file_system_t* system; /**< Its file system. */
    void* state; /**< What the file system keeps for it. */
    size_t size; /**< The bytes of memory for the contents of its files. */
    char* memory; /**< This memory. ja_volumes_place() sets it. */
};

/**
 * @typename jet_volume_use_t
 *
 * @description
 * What a partition may do with a volume (@p{<Volume>} of its config.xml).
 */
typedef struct {
    jet_volume_t* volume; /**< The volume. */
    const char* name; /**< The name that it has in the partition. */
    pok_bool_t may_write; /**< Whether the partition may change it. */
} jet_volume_use_t;

/* The volumes of the module. Set in deployment.c. */
extern jet_volume_t jet_volumes[];
extern const uint32_t jet_volumes_n;

/** @prototypes */

// Makes all volumes ready, when the kernel starts.
void jet_volumes_init(void);

// Closes all files of the current partition, when it starts or stops.
void jet_volumes_close_all(void);

// Tells what one of the volumes of the current partition is like.
int32_t jet_volume_get_status(uint32_t volume,
    jet_volume_status_t* JET_USER status);

// Opens a file or a directory, and creates a file if this is wanted.
int32_t jet_file_open(const jet_file_path_t* JET_USER path, uint32_t flags,
    uint32_t mode, jet_file_status_t* JET_USER status);

// Closes it again.
int32_t jet_file_close(uint32_t id);

// Reads a part of an open file.
int32_t jet_file_read(uint32_t id, void* JET_USER data,
    jet_file_part_t* JET_USER part);

// Writes a part of an open file.
int32_t jet_file_write(uint32_t id, const void* JET_USER data,
    jet_file_part_t* JET_USER part);

// Gives an open file another size.
int32_t jet_file_resize(uint32_t id, uint64_t size);

// Waits until an open file is on the device of its volume.
int32_t jet_file_sync(uint32_t id);

// Tells what an open file is like.
int32_t jet_file_get_status(uint32_t id, jet_file_status_t* JET_USER status);

// Gives the next name of an open directory.
int32_t jet_file_read_directory(uint32_t id, jet_file_entry_t* JET_USER entry);

// Tells what the file with a path is like.
int32_t jet_file_find(const jet_file_path_t* JET_USER path,
    jet_file_status_t* JET_USER status);

// Creates a directory.
int32_t jet_file_make_directory(const jet_file_path_t* JET_USER path,
    uint32_t mode);

// Gives a file one more name.
int32_t jet_file_link(const jet_file_path_t* JET_USER from,
    const jet_file_path_t* JET_USER to);

// Removes a name of a file, or an empty directory.
int32_t jet_file_remove(const jet_file_path_t* JET_USER path,
    pok_bool_t is_directory);

// Gives a file or a directory another path.
int32_t jet_file_rename(const jet_file_path_t* JET_USER from,
    const jet_file_path_t* JET_USER to);

/** @endprototypes */

#endif /* JET_KERNEL_FS_VOLUME_H */
