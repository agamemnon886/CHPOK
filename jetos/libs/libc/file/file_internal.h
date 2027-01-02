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
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: DESCRIPTOR_QUEUE.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: the files on the volumes: open
 * files, paths, the working directory and directories. What read(), write() and
 * close() do with a file is there for the streams, too.
 */

/*
	What the files of libc for descriptors share: the table of descriptors,
	the open files and the paths.

	Threads that use files at the same time are in these critical sections,
	always in this order:

	- that of an open file (__libc_file_t): its offset, and whether it is
	  still open. A read of one file delays nobody who uses another one.
	- __libc_change_section: what changes the volumes, and the working
	  directory. The kernel can prepare only one change of a volume at a
	  time.
	- __libc_thread_section: the table of descriptors. Each stay in it is
	  short.

	MISRA C:2025 Rule 20.15 deviation (this header): the names that begin
	with two underscores are reserved for the implementation, which this is.
*/

#ifndef LIBJET_FILE_INTERNAL_H
#define LIBJET_FILE_INTERNAL_H

#include <dirent.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <msection.h>
#include <uapi/file_types.h>

/**
 * @macroname PROT_SUPPORTED
 *
 * @description
 * The access that mmap() can give: the code in a memory block can't be
 * executed.
 */
#define PROT_SUPPORTED ((unsigned int) PROT_READ | (unsigned int) PROT_WRITE)

/**
 * @macroname FILE_PERMISSIONS
 *
 * @description
 * The permission bits of a mode: those of the user, of the group and of the
 * others.
 */
#define FILE_PERMISSIONS (S_IRWXU | S_IRWXG | S_IRWXO)

/**
 * @macroname FILE_ROOT_MODE
 *
 * @description
 * The mode of the root directory: everybody may read it and search in it, but
 * nobody can change it.
 */
#define FILE_ROOT_MODE \
    (S_IRUSR | S_IXUSR | S_IRGRP | S_IXGRP | S_IROTH | S_IXOTH)

/**
 * @name Devices
 * What @p st_dev of a @p{struct stat} tells. The number of a file on its device
 * is @p{st_ino}.
 * @{
 */

/**
 * @macroname DEVICE_SHM
 *
 * @description
 * The shared memory objects.
 */
#define DEVICE_SHM 0U

/**
 * @macroname DEVICE_ROOT
 *
 * @description
 * What is on no volume: the root directory, the console and the sockets.
 */
#define DEVICE_ROOT 1U

/**
 * @macroname DEVICE_VOLUMES
 *
 * @description
 * The first volume of the partition. The others follow.
 */
#define DEVICE_VOLUMES 2U

/** @} */

/**
 * @name Numbers of files
 * What @p st_ino of a @p{struct stat} tells.
 * @{
 */

/**
 * @macroname INODE_FIRST
 *
 * @description
 * What is added to the number that the kernel gives to a file or an object:
 * then none has the number 0, which means nothing for many programs. So it is
 * also the number of the root directory on its device.
 */
#define INODE_FIRST 1U

/**
 * @macroname INODE_CONSOLE
 *
 * @description
 * The console, on the device @p{DEVICE_ROOT}.
 */
#define INODE_CONSOLE 2U

/**
 * @macroname INODE_SOCKETS
 *
 * @description
 * The socket with the descriptor 0, on the device @p{DEVICE_ROOT}. The others
 * follow.
 */
#define INODE_SOCKETS 3U

/** @} */

/**
 * @macroname OPEN_FLAGS
 *
 * @description
 * The flags that open() knows.
 */
#define OPEN_FLAGS \
    ((unsigned int) O_ACCMODE | (unsigned int) O_APPEND | \
     (unsigned int) O_CLOEXEC | (unsigned int) O_CLOFORK | \
     (unsigned int) O_CREAT | (unsigned int) O_DIRECTORY | \
     (unsigned int) O_DSYNC | (unsigned int) O_EXCL | \
     (unsigned int) O_NOCTTY | (unsigned int) O_NOFOLLOW | \
     (unsigned int) O_NONBLOCK | (unsigned int) O_RSYNC | \
     (unsigned int) O_SYNC | (unsigned int) O_TRUNC | \
     (unsigned int) O_TTY_INIT)

/**
 * @typename __libc_descriptor_e
 *
 * @description
 * What a descriptor refers to.
 */
typedef enum {
    DESCRIPTOR_FREE = 0, /**< Nothing: no function has opened it. */
    DESCRIPTOR_STREAM, /**< The console: 0, 1 and 2. */
    DESCRIPTOR_SHM, /**< A shared memory object. */
    DESCRIPTOR_SOCKET, /**< A socket. */
    DESCRIPTOR_QUEUE, /**< A message queue. */
    DESCRIPTOR_RESERVED, /**< Nothing yet: open() is opening a file for it. */
    DESCRIPTOR_ROOT, /**< The root directory, which the library makes. */
    DESCRIPTOR_FILE /**< A file or a directory on a volume. */
} __libc_descriptor_e;

/**
 * @typename __libc_descriptor_t
 *
 * @description
 * A descriptor of the partition.
 */
typedef struct {
    __libc_descriptor_e type; /**< What it refers to. */
    bool may_write; /**< Whether it is open for writing. */
    uint32_t object; /**< The number of the object in the kernel. */
} __libc_descriptor_t;

/**
 * @typename __libc_file_t
 *
 * @description
 * What the library knows of an open file besides its descriptor.
 */
typedef struct {
    msection_t section; /**< The critical section of its threads. */
    bool is_ready; /**< Whether @p section is initialized. */
    dev_t device; /**< The device on which it is. */
    off_t offset; /**< Where the next read or write begins. */
} __libc_file_t;

/**
 * @typename __libc_path_end_e
 *
 * @description
 * What a path that the application has given ends with.
 */
typedef enum {
    PATH_ENDS_NAME = 0, /**< A name, or only the slash of the root directory. */
    PATH_ENDS_SLASH, /**< A name with a slash behind it: a directory. */
    PATH_ENDS_DOT, /**< A dot, which is the directory before it. */
    PATH_ENDS_DOT_DOT /**< Two dots: the parent of the directory before it. */
} __libc_path_end_e;

/**
 * @typename __libc_path_t
 *
 * @description
 * Where a path that the application has given leads to.
 */
typedef struct {
    /**
     * The absolute path without needless slashes and dots: a slash and a name
     * for each step. That of the root directory is empty.
     */
    char path[PATH_MAX];
    __libc_path_end_e end; /**< How the path of the application ends. */
    /** Whether the partition may change the volume, or the memory block. */
    bool may_write;
    jet_file_path_t file; /**< The part of @p path behind the volume. */
} __libc_path_t;

/**
 * @typename __libc_path_errors_t
 *
 * @description
 * What a function gives for a path that leads into no volume.
 */
typedef struct {
    int root; /**< It is the root directory. */
    int missing; /**< It would be a name in the root directory. */
} __libc_path_errors_t;

/**
 * @typename DIR
 *
 * @description
 * A directory that opendir() has opened.
 */
struct __libc_directory {
    bool is_open; /**< Whether closedir() has not closed it yet. */
    int fildes; /**< Its descriptor. */
    uint32_t next; /**< Where the search for the next name begins. */
    struct dirent entry; /**< The name that readdir() has returned. */
};

/*
	The critical section of what changes the volumes, and of the working
	directory.
*/
extern msection_t __libc_change_section;

/** @prototypes */

/*
	Gives the lowest number of a descriptor that is free, or -1 if there is
	none. In __libc_thread_section.
*/
int __libc_descriptor_find(void);

// Sets what a descriptor refers to. In __libc_thread_section.
void __libc_descriptor_set(int fildes, __libc_descriptor_t descriptor);

/*
	Tells what a descriptor refers to: DESCRIPTOR_FREE also for a wrong
	number. In __libc_thread_section.
*/
__libc_descriptor_t __libc_descriptor_look(int fildes);

// The same, for a thread that isn't in this section.
__libc_descriptor_t __libc_descriptor_get(int fildes);

/*
	Takes the lowest descriptor that is free for a file that is to be
	opened. Until __libc_file_set(), it isn't open for any function. Returns
	-1 if there is none.
*/
int __libc_file_reserve(void);

/*
	Sets what a reserved descriptor refers to: a file, whose offset is 0
	then, or nothing if the file could not be opened.
*/
void __libc_file_set(int fildes, __libc_descriptor_t descriptor, dev_t device);

/*
	Begins a call that uses the open file of a descriptor, and tells what
	the descriptor refers to. Returns NULL if it is none of a file. If not,
	the thread is in the critical section of the file until
	__libc_file_end(), and nobody closes it meanwhile.
*/
__libc_file_t *__libc_file_begin(int fildes, __libc_descriptor_t *descriptor);
void __libc_file_end(__libc_file_t *file);

/*
	Opens a file as open() does, and stores the descriptor. Returns 0 or the
	error number.
*/
int __libc_file_open(const char *path, unsigned int oflag, mode_t mode,
                     int *fildes);

/*
	What read(), write() and close() do with every descriptor but that of a
	socket, for which the error is EBADF here. The streams of <stdio.h> call
	these functions: a thread must not wait at a socket while it is in a
	critical section. The last one returns 0 or the error number.
*/
ssize_t __libc_file_read(int fildes, void *buf, size_t nbyte);
ssize_t __libc_file_write(int fildes, const void *buf, size_t nbyte);
int __libc_file_close(int fildes);

/*
	The error number of a function for files that can't do anything with a
	descriptor: EBADF if it isn't open, or error.
*/
int __libc_file_refuse(const __libc_descriptor_t *descriptor, int error);

/*
	Makes the error number of a function of the library of that of a system
	call for files.
*/
int __libc_file_error(int32_t error);

// Takes away the permissions that umask() doesn't let a new file have.
mode_t __libc_file_mode(mode_t mode);

/*
	Finds out where a path leads to: resolves its dots, and the working
	directory before a relative one. Returns 0 or the error number.
*/
int __libc_path_resolve(const char *path, __libc_path_t *place);

/*
	Finds the volume of a path that is not that of the root directory: fills
	in file and may_write. Returns false if it leads into no volume.
*/
bool __libc_path_locate(__libc_path_t *place);

/*
	Does both for a function that changes something. Returns 0, the error
	number, or one of errors if the path leads into no volume.
*/
int __libc_path_take(const char *path, const __libc_path_errors_t *errors,
                     __libc_path_t *place);

// Tells what is there where a path leads to. Returns 0 or the error number.
int __libc_path_find(__libc_path_t *place, struct stat *buf);

/*
	Whether a path leads to a directory in which the partition may search
	for names. Returns 0 or the error number.
*/
int __libc_path_enter(__libc_path_t *place);

/*
	The error number of a function that takes no directory, for a path that
	only a directory can have: is_one if there is such a directory, or what
	is wrong with the path.
*/
int __libc_path_refuse(__libc_path_t *place, int is_one);

/*
	Makes the error number of a function of that of a system call that
	changes something. A volume refuses a change before it looks for the
	file: if the file isn't there, or the directory for a new name, this is
	the error. The path can be another one afterwards.
*/
int __libc_path_error(__libc_path_t *place, bool is_new, int32_t error);

// Stores the path of the working directory: an empty one is the root directory.
void __libc_directory_copy(char path[PATH_MAX]);

/*
	Whether a path leads to the working directory, or to a directory in
	which it is. In __libc_change_section.
*/
bool __libc_directory_is_in(const char *path);

/** @endprototypes */

#endif /* LIBJET_FILE_INTERNAL_H */
