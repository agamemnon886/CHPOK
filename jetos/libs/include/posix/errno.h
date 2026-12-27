/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 */

/*
 * The <errno.h> of POSIX.1-2024 (XBD <errno.h>) for the kernel, the libraries
 * and the partitions: the error numbers E2BIG to EXDEV and EOK, which the
 * kernel returns for a service (EOK when it succeeds), and, for libc, errno,
 * the error number of the calling process. The kernel, which is built with
 * __JETOS_KERNEL__ defined, has no errno: only libc defines __errno_location().
 *
 * The error numbers were the POK_ERRNO_* codes of
 * kernel/include/uapi/jetos_errno.h in the kernel, and macros of an <errno.h>
 * of its own in libc: this header replaces both.
 */

/*
 * MISRA C:2025 Rule 5.10 and Rule 20.15 deviation (this header): this is the
 * <errno.h> header of the standard library (the kernel, the libraries and the
 * partitions are built freestanding, without the system one), so it defines
 * the standard names errno and E2BIG to EXDEV, and EOK, and declares
 * __errno_location() and __errno_init(), names that the standard reserves
 * for the implementation.
 */
#ifndef EJETOS_ERRNO_H
#define EJETOS_ERRNO_H

#if !defined(__JETOS_KERNEL__)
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
#endif

/**
 * @macroname EOK
 *
 * @description
 * The result of a service of the kernel, or of a function of the libraries,
 * that succeeds: 0, which no error number is.
 */
#define EOK 0

/**
 * @name Error numbers
 * The error numbers that the kernel returns for a service that fails and
 * that the functions of the C library store in errno: positive constants
 * of type int, each different from the others (the values are those of
 * Linux), except EWOULDBLOCK and EOPNOTSUPP, which are EAGAIN and ENOTSUP.
 * They are in the order of their values, each alias after the number that
 * it equals. The message that strerror() gives for each is its description
 * below, capitalised.
 * @{
 */

/**
 * @macroname EPERM
 *
 * @description
 * The error number for: operation not allowed for the caller.
 */
#define EPERM 1

/**
 * @macroname ENOENT
 *
 * @description
 * The error number for: file or directory not found.
 */
#define ENOENT 2

/**
 * @macroname ESRCH
 *
 * @description
 * The error number for: process not found.
 */
#define ESRCH 3

/**
 * @macroname EINTR
 *
 * @description
 * The error number for: call interrupted.
 */
#define EINTR 4

/**
 * @macroname EIO
 *
 * @description
 * The error number for: input or output failed.
 */
#define EIO 5

/**
 * @macroname ENXIO
 *
 * @description
 * The error number for: device or address not found.
 */
#define ENXIO 6

/**
 * @macroname E2BIG
 *
 * @description
 * The error number for: arguments too long.
 */
#define E2BIG 7

/**
 * @macroname ENOEXEC
 *
 * @description
 * The error number for: file is not an executable.
 */
#define ENOEXEC 8

/**
 * @macroname EBADF
 *
 * @description
 * The error number for: file descriptor not valid.
 */
#define EBADF 9

/**
 * @macroname ECHILD
 *
 * @description
 * The error number for: no child process to wait for.
 */
#define ECHILD 10

/**
 * @macroname EAGAIN
 *
 * @description
 * The error number for: resource busy, try again later.
 */
#define EAGAIN 11

/**
 * @macroname EWOULDBLOCK
 *
 * @description
 * The error number for: resource busy, try again later; the same as EAGAIN.
 */
#define EWOULDBLOCK EAGAIN

/**
 * @macroname ENOMEM
 *
 * @description
 * The error number for: out of memory.
 */
#define ENOMEM 12

/**
 * @macroname EACCES
 *
 * @description
 * The error number for: access denied.
 */
#define EACCES 13

/**
 * @macroname EFAULT
 *
 * @description
 * The error number for: address not accessible.
 */
#define EFAULT 14

/**
 * @macroname EBUSY
 *
 * @description
 * The error number for: resource in use.
 */
#define EBUSY 16

/**
 * @macroname EEXIST
 *
 * @description
 * The error number for: file already exists.
 */
#define EEXIST 17

/**
 * @macroname EXDEV
 *
 * @description
 * The error number for: link across file systems.
 */
#define EXDEV 18

/**
 * @macroname ENODEV
 *
 * @description
 * The error number for: device not found.
 */
#define ENODEV 19

/**
 * @macroname ENOTDIR
 *
 * @description
 * The error number for: path component is not a directory.
 */
#define ENOTDIR 20

/**
 * @macroname EISDIR
 *
 * @description
 * The error number for: file is a directory.
 */
#define EISDIR 21

/**
 * @macroname EINVAL
 *
 * @description
 * The error number for: argument not valid.
 */
#define EINVAL 22

/**
 * @macroname ENFILE
 *
 * @description
 * The error number for: system limit of open files reached.
 */
#define ENFILE 23

/**
 * @macroname EMFILE
 *
 * @description
 * The error number for: process limit of open files reached.
 */
#define EMFILE 24

/**
 * @macroname ENOTTY
 *
 * @description
 * The error number for: control operation not suited to the device.
 */
#define ENOTTY 25

/**
 * @macroname ETXTBSY
 *
 * @description
 * The error number for: executable file in use.
 */
#define ETXTBSY 26

/**
 * @macroname EFBIG
 *
 * @description
 * The error number for: file size limit exceeded.
 */
#define EFBIG 27

/**
 * @macroname ENOSPC
 *
 * @description
 * The error number for: device full.
 */
#define ENOSPC 28

/**
 * @macroname ESPIPE
 *
 * @description
 * The error number for: seek not possible on this file.
 */
#define ESPIPE 29

/**
 * @macroname EROFS
 *
 * @description
 * The error number for: file system mounted read-only.
 */
#define EROFS 30

/**
 * @macroname EMLINK
 *
 * @description
 * The error number for: link count limit reached.
 */
#define EMLINK 31

/**
 * @macroname EPIPE
 *
 * @description
 * The error number for: pipe or socket closed by its reader.
 */
#define EPIPE 32

/**
 * @macroname EDOM
 *
 * @description
 * The error number for: argument outside the domain of the function.
 */
#define EDOM 33

/**
 * @macroname ERANGE
 *
 * @description
 * The error number for: result out of range.
 */
#define ERANGE 34

/**
 * @macroname EDEADLK
 *
 * @description
 * The error number for: deadlock avoided.
 */
#define EDEADLK 35

/**
 * @macroname ENAMETOOLONG
 *
 * @description
 * The error number for: path name too long.
 */
#define ENAMETOOLONG 36

/**
 * @macroname ENOLCK
 *
 * @description
 * The error number for: lock table full.
 */
#define ENOLCK 37

/**
 * @macroname ENOSYS
 *
 * @description
 * The error number for: function not available.
 */
#define ENOSYS 38

/**
 * @macroname ENOTEMPTY
 *
 * @description
 * The error number for: directory has entries.
 */
#define ENOTEMPTY 39

/**
 * @macroname ELOOP
 *
 * @description
 * The error number for: symbolic links nested too deeply.
 */
#define ELOOP 40

/**
 * @macroname ENOMSG
 *
 * @description
 * The error number for: no message of the requested type.
 */
#define ENOMSG 42

/**
 * @macroname EIDRM
 *
 * @description
 * The error number for: object identifier removed.
 */
#define EIDRM 43

/**
 * @macroname ENOLINK
 *
 * @description
 * The error number for: link to a remote machine lost.
 */
#define ENOLINK 67

/**
 * @macroname EPROTO
 *
 * @description
 * The error number for: protocol failure.
 */
#define EPROTO 71

/**
 * @macroname EMULTIHOP
 *
 * @description
 * The error number for: multihop attempt.
 */
#define EMULTIHOP 72

/**
 * @macroname EBADMSG
 *
 * @description
 * The error number for: message not valid.
 */
#define EBADMSG 74

/**
 * @macroname EOVERFLOW
 *
 * @description
 * The error number for: value does not fit its type.
 */
#define EOVERFLOW 75

/**
 * @macroname EILSEQ
 *
 * @description
 * The error number for: invalid sequence of bytes for a character.
 */
#define EILSEQ 84

/**
 * @macroname ENOTSOCK
 *
 * @description
 * The error number for: file descriptor is not a socket.
 */
#define ENOTSOCK 88

/**
 * @macroname EDESTADDRREQ
 *
 * @description
 * The error number for: destination address missing.
 */
#define EDESTADDRREQ 89

/**
 * @macroname EMSGSIZE
 *
 * @description
 * The error number for: message too big.
 */
#define EMSGSIZE 90

/**
 * @macroname EPROTOTYPE
 *
 * @description
 * The error number for: protocol not suited to the socket.
 */
#define EPROTOTYPE 91

/**
 * @macroname ENOPROTOOPT
 *
 * @description
 * The error number for: protocol option not available.
 */
#define ENOPROTOOPT 92

/**
 * @macroname EPROTONOSUPPORT
 *
 * @description
 * The error number for: protocol unknown to the system.
 */
#define EPROTONOSUPPORT 93

/**
 * @macroname ESOCKTNOSUPPORT
 *
 * @description
 * The error number for: socket type unknown.
 */
#define ESOCKTNOSUPPORT 94

/**
 * @macroname ENOTSUP
 *
 * @description
 * The error number for: operation unsupported.
 */
#define ENOTSUP 95

/**
 * @macroname EOPNOTSUPP
 *
 * @description
 * The error number for: operation unsupported; the same as ENOTSUP.
 */
#define EOPNOTSUPP ENOTSUP

/**
 * @macroname EAFNOSUPPORT
 *
 * @description
 * The error number for: address family unknown.
 */
#define EAFNOSUPPORT 97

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
 * @macroname ENETDOWN
 *
 * @description
 * The error number for: network down.
 */
#define ENETDOWN 100

/**
 * @macroname ENETUNREACH
 *
 * @description
 * The error number for: network not reachable.
 */
#define ENETUNREACH 101

/**
 * @macroname ENETRESET
 *
 * @description
 * The error number for: connection dropped by the network.
 */
#define ENETRESET 102

/**
 * @macroname ECONNABORTED
 *
 * @description
 * The error number for: connection abandoned.
 */
#define ECONNABORTED 103

/**
 * @macroname ECONNRESET
 *
 * @description
 * The error number for: connection closed by the peer.
 */
#define ECONNRESET 104

/**
 * @macroname ENOBUFS
 *
 * @description
 * The error number for: out of buffer space.
 */
#define ENOBUFS 105

/**
 * @macroname EISCONN
 *
 * @description
 * The error number for: socket already connected.
 */
#define EISCONN 106

/**
 * @macroname ENOTCONN
 *
 * @description
 * The error number for: socket not connected.
 */
#define ENOTCONN 107

/**
 * @macroname ETIMEDOUT
 *
 * @description
 * The error number for: time limit reached.
 */
#define ETIMEDOUT 110

/**
 * @macroname ECONNREFUSED
 *
 * @description
 * The error number for: connection rejected.
 */
#define ECONNREFUSED 111

/**
 * @macroname EHOSTUNREACH
 *
 * @description
 * The error number for: host not reachable.
 */
#define EHOSTUNREACH 113

/**
 * @macroname EALREADY
 *
 * @description
 * The error number for: request already pending.
 */
#define EALREADY 114

/**
 * @macroname EINPROGRESS
 *
 * @description
 * The error number for: operation still in progress.
 */
#define EINPROGRESS 115

/**
 * @macroname ESTALE
 *
 * @description
 * The error number for: file handle no longer valid.
 */
#define ESTALE 116

/**
 * @macroname EDQUOT
 *
 * @description
 * The error number for: storage quota exceeded.
 */
#define EDQUOT 122

/**
 * @macroname ECANCELED
 *
 * @description
 * The error number for: operation cancelled.
 */
#define ECANCELED 125

/**
 * @macroname EOWNERDEAD
 *
 * @description
 * The error number for: owner of the lock died.
 */
#define EOWNERDEAD 130

/**
 * @macroname ENOTRECOVERABLE
 *
 * @description
 * The error number for: state cannot be recovered.
 */
#define ENOTRECOVERABLE 131

/** @} */

#endif /* EJETOS_ERRNO_H */
