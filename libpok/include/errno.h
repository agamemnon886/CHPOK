/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: the <errno.h> of POSIX.1-2024:
 * errno is a macro that gives the error number of the calling process
 * (__errno_location(), of the C library), no longer one uint32_t object for
 * the whole partition, and the header defines the error numbers E2BIG to
 * EXDEV (their values are those of Linux); it no longer includes
 * <uapi/errno.h> and <types.h> (libpok's code takes the POK_ERRNO_* codes
 * from <uapi/jetos_errno.h>, as uapi/errno.h is renamed).
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is
 * the <errno.h> header of libpok's own C library (partitions are built
 * freestanding, without the system one), so it defines the standard names
 * errno and E2BIG to EXDEV, and declares __errno_location() and
 * __errno_init(), names that the standard reserves for the
 * implementation.
 */
#ifndef LIBJET_ERRNO_H
#define LIBJET_ERRNO_H

/** @prototypes */
int *__errno_location(void);
void __errno_init(void);
/** @endprototypes */

/**
 * @macroname errno
 *
 * @description
 * The error number of the calling process: an lvalue of type int, of its own
 * for each process of the partition, in which the functions of the C library
 * store the number of the error that they report (the value that
 * @p{__errno_location()} points to).
 */
#define errno (*__errno_location())

/**
 * @name Error numbers
 * The error numbers that the functions of the C library store in errno:
 * positive constants of type int, each different from the others (the
 * values are those of Linux), except EWOULDBLOCK and EOPNOTSUPP, which are
 * EAGAIN and ENOTSUP. The message that strerror() gives for each is its
 * description below, capitalised.
 * @{
 */

/**
 * @macroname E2BIG
 *
 * @description
 * The error number for: arguments too long.
 */
#define E2BIG 7

/**
 * @macroname EACCES
 *
 * @description
 * The error number for: access denied.
 */
#define EACCES 13

/**
 * @macroname EADDRINUSE
 *
 * @description
 * The error number for: address already used.
 */
#define EADDRINUSE 98

/**
 * @macroname EADDRNOTAVAIL
 *
 * @description
 * The error number for: address cannot be assigned.
 */
#define EADDRNOTAVAIL 99

/**
 * @macroname EAFNOSUPPORT
 *
 * @description
 * The error number for: address family unknown.
 */
#define EAFNOSUPPORT 97

/**
 * @macroname EAGAIN
 *
 * @description
 * The error number for: resource busy, try again later.
 */
#define EAGAIN 11

/**
 * @macroname EALREADY
 *
 * @description
 * The error number for: request already pending.
 */
#define EALREADY 114

/**
 * @macroname EBADF
 *
 * @description
 * The error number for: file descriptor not valid.
 */
#define EBADF 9

/**
 * @macroname EBADMSG
 *
 * @description
 * The error number for: message not valid.
 */
#define EBADMSG 74

/**
 * @macroname EBUSY
 *
 * @description
 * The error number for: resource in use.
 */
#define EBUSY 16

/**
 * @macroname ECANCELED
 *
 * @description
 * The error number for: operation cancelled.
 */
#define ECANCELED 125

/**
 * @macroname ECHILD
 *
 * @description
 * The error number for: no child process to wait for.
 */
#define ECHILD 10

/**
 * @macroname ECONNABORTED
 *
 * @description
 * The error number for: connection abandoned.
 */
#define ECONNABORTED 103

/**
 * @macroname ECONNREFUSED
 *
 * @description
 * The error number for: connection rejected.
 */
#define ECONNREFUSED 111

/**
 * @macroname ECONNRESET
 *
 * @description
 * The error number for: connection closed by the peer.
 */
#define ECONNRESET 104

/**
 * @macroname EDEADLK
 *
 * @description
 * The error number for: deadlock avoided.
 */
#define EDEADLK 35

/**
 * @macroname EDESTADDRREQ
 *
 * @description
 * The error number for: destination address missing.
 */
#define EDESTADDRREQ 89

/**
 * @macroname EDOM
 *
 * @description
 * The error number for: argument outside the domain of the function.
 */
#define EDOM 33

/**
 * @macroname EDQUOT
 *
 * @description
 * The error number for: storage quota exceeded.
 */
#define EDQUOT 122

/**
 * @macroname EEXIST
 *
 * @description
 * The error number for: file already exists.
 */
#define EEXIST 17

/**
 * @macroname EFAULT
 *
 * @description
 * The error number for: address not accessible.
 */
#define EFAULT 14

/**
 * @macroname EFBIG
 *
 * @description
 * The error number for: file size limit exceeded.
 */
#define EFBIG 27

/**
 * @macroname EHOSTUNREACH
 *
 * @description
 * The error number for: host not reachable.
 */
#define EHOSTUNREACH 113

/**
 * @macroname EIDRM
 *
 * @description
 * The error number for: object identifier removed.
 */
#define EIDRM 43

/**
 * @macroname EILSEQ
 *
 * @description
 * The error number for: invalid sequence of bytes for a character.
 */
#define EILSEQ 84

/**
 * @macroname EINPROGRESS
 *
 * @description
 * The error number for: operation still in progress.
 */
#define EINPROGRESS 115

/**
 * @macroname EINTR
 *
 * @description
 * The error number for: call interrupted.
 */
#define EINTR 4

/**
 * @macroname EINVAL
 *
 * @description
 * The error number for: argument not valid.
 */
#define EINVAL 22

/**
 * @macroname EIO
 *
 * @description
 * The error number for: input or output failed.
 */
#define EIO 5

/**
 * @macroname EISCONN
 *
 * @description
 * The error number for: socket already connected.
 */
#define EISCONN 106

/**
 * @macroname EISDIR
 *
 * @description
 * The error number for: file is a directory.
 */
#define EISDIR 21

/**
 * @macroname ELOOP
 *
 * @description
 * The error number for: symbolic links nested too deeply.
 */
#define ELOOP 40

/**
 * @macroname EMFILE
 *
 * @description
 * The error number for: process limit of open files reached.
 */
#define EMFILE 24

/**
 * @macroname EMLINK
 *
 * @description
 * The error number for: link count limit reached.
 */
#define EMLINK 31

/**
 * @macroname EMSGSIZE
 *
 * @description
 * The error number for: message too big.
 */
#define EMSGSIZE 90

/**
 * @macroname EMULTIHOP
 *
 * @description
 * The error number for: multihop attempt.
 */
#define EMULTIHOP 72

/**
 * @macroname ENAMETOOLONG
 *
 * @description
 * The error number for: path name too long.
 */
#define ENAMETOOLONG 36

/**
 * @macroname ENETDOWN
 *
 * @description
 * The error number for: network down.
 */
#define ENETDOWN 100

/**
 * @macroname ENETRESET
 *
 * @description
 * The error number for: connection dropped by the network.
 */
#define ENETRESET 102

/**
 * @macroname ENETUNREACH
 *
 * @description
 * The error number for: network not reachable.
 */
#define ENETUNREACH 101

/**
 * @macroname ENFILE
 *
 * @description
 * The error number for: system limit of open files reached.
 */
#define ENFILE 23

/**
 * @macroname ENOBUFS
 *
 * @description
 * The error number for: out of buffer space.
 */
#define ENOBUFS 105

/**
 * @macroname ENODEV
 *
 * @description
 * The error number for: device not found.
 */
#define ENODEV 19

/**
 * @macroname ENOENT
 *
 * @description
 * The error number for: file or directory not found.
 */
#define ENOENT 2

/**
 * @macroname ENOEXEC
 *
 * @description
 * The error number for: file is not an executable.
 */
#define ENOEXEC 8

/**
 * @macroname ENOLCK
 *
 * @description
 * The error number for: lock table full.
 */
#define ENOLCK 37

/**
 * @macroname ENOLINK
 *
 * @description
 * The error number for: link to a remote machine lost.
 */
#define ENOLINK 67

/**
 * @macroname ENOMEM
 *
 * @description
 * The error number for: out of memory.
 */
#define ENOMEM 12

/**
 * @macroname ENOMSG
 *
 * @description
 * The error number for: no message of the requested type.
 */
#define ENOMSG 42

/**
 * @macroname ENOPROTOOPT
 *
 * @description
 * The error number for: protocol option not available.
 */
#define ENOPROTOOPT 92

/**
 * @macroname ENOSPC
 *
 * @description
 * The error number for: device full.
 */
#define ENOSPC 28

/**
 * @macroname ENOSYS
 *
 * @description
 * The error number for: function not available.
 */
#define ENOSYS 38

/**
 * @macroname ENOTCONN
 *
 * @description
 * The error number for: socket not connected.
 */
#define ENOTCONN 107

/**
 * @macroname ENOTDIR
 *
 * @description
 * The error number for: path component is not a directory.
 */
#define ENOTDIR 20

/**
 * @macroname ENOTEMPTY
 *
 * @description
 * The error number for: directory has entries.
 */
#define ENOTEMPTY 39

/**
 * @macroname ENOTRECOVERABLE
 *
 * @description
 * The error number for: state cannot be recovered.
 */
#define ENOTRECOVERABLE 131

/**
 * @macroname ENOTSOCK
 *
 * @description
 * The error number for: file descriptor is not a socket.
 */
#define ENOTSOCK 88

/**
 * @macroname ENOTSUP
 *
 * @description
 * The error number for: operation unsupported.
 */
#define ENOTSUP 95

/**
 * @macroname ENOTTY
 *
 * @description
 * The error number for: control operation not suited to the device.
 */
#define ENOTTY 25

/**
 * @macroname ENXIO
 *
 * @description
 * The error number for: device or address not found.
 */
#define ENXIO 6

/**
 * @macroname EOPNOTSUPP
 *
 * @description
 * The error number for: operation unsupported; the same as ENOTSUP.
 */
#define EOPNOTSUPP ENOTSUP

/**
 * @macroname EOVERFLOW
 *
 * @description
 * The error number for: value does not fit its type.
 */
#define EOVERFLOW 75

/**
 * @macroname EOWNERDEAD
 *
 * @description
 * The error number for: owner of the lock died.
 */
#define EOWNERDEAD 130

/**
 * @macroname EPERM
 *
 * @description
 * The error number for: operation not allowed for the caller.
 */
#define EPERM 1

/**
 * @macroname EPIPE
 *
 * @description
 * The error number for: pipe or socket closed by its reader.
 */
#define EPIPE 32

/**
 * @macroname EPROTO
 *
 * @description
 * The error number for: protocol failure.
 */
#define EPROTO 71

/**
 * @macroname EPROTONOSUPPORT
 *
 * @description
 * The error number for: protocol unknown to the system.
 */
#define EPROTONOSUPPORT 93

/**
 * @macroname EPROTOTYPE
 *
 * @description
 * The error number for: protocol not suited to the socket.
 */
#define EPROTOTYPE 91

/**
 * @macroname ERANGE
 *
 * @description
 * The error number for: result out of range.
 */
#define ERANGE 34

/**
 * @macroname EROFS
 *
 * @description
 * The error number for: file system mounted read-only.
 */
#define EROFS 30

/**
 * @macroname ESOCKTNOSUPPORT
 *
 * @description
 * The error number for: socket type unknown.
 */
#define ESOCKTNOSUPPORT 94

/**
 * @macroname ESPIPE
 *
 * @description
 * The error number for: seek not possible on this file.
 */
#define ESPIPE 29

/**
 * @macroname ESRCH
 *
 * @description
 * The error number for: process not found.
 */
#define ESRCH 3

/**
 * @macroname ESTALE
 *
 * @description
 * The error number for: file handle no longer valid.
 */
#define ESTALE 116

/**
 * @macroname ETIMEDOUT
 *
 * @description
 * The error number for: time limit reached.
 */
#define ETIMEDOUT 110

/**
 * @macroname ETXTBSY
 *
 * @description
 * The error number for: executable file in use.
 */
#define ETXTBSY 26

/**
 * @macroname EWOULDBLOCK
 *
 * @description
 * The error number for: resource busy, try again later; the same as EAGAIN.
 */
#define EWOULDBLOCK EAGAIN

/**
 * @macroname EXDEV
 *
 * @description
 * The error number for: link across file systems.
 */
#define EXDEV 18

/** @} */

#endif /* LIBJET_ERRNO_H */
