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
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: moved from
 * libpok/include/arinc653/mutex.h; the comments name the files by their new
 * places.
 */

/*
 * ARINC 653 mutex services (Part 1, added in Supplement 4).
 *
 * Types, constants and prototypes as in the ARINC653.h header published
 * with ARINC 653P1-5. The number of mutexes of a partition is set by
 * <ARINC653_Mutexes Count="..."/> in the partition's configuration.
 */

#include <config.h>

#ifdef POK_NEEDS_ARINC653_MUTEX
#ifndef APEX_MUTEX
#define APEX_MUTEX

#ifndef POK_NEEDS_ARINC653_PROCESS

/* Documented in jetos/libs/include/config.h. */
#define POK_NEEDS_ARINC653_PROCESS 1
#endif

#include <arinc653/types.h>
#include <arinc653/process.h>

/**
 * @macroname MAX_NUMBER_OF_MUTEXES
 *
 * @description
 * The maximum number of mutexes of a partition
 * (SYSTEM_LIMIT_NUMBER_OF_MUTEXES).
 */
#define MAX_NUMBER_OF_MUTEXES   SYSTEM_LIMIT_NUMBER_OF_MUTEXES

/**
 * @typename MUTEX_NAME_TYPE
 *
 * @description
 * The name of a mutex.
 */
typedef NAME_TYPE        MUTEX_NAME_TYPE;

/**
 * @typename MUTEX_ID_TYPE
 *
 * @description
 * The identifier of a mutex (or NO_MUTEX_OWNED, PREEMPTION_LOCK_MUTEX).
 */
typedef APEX_INTEGER     MUTEX_ID_TYPE;

/**
 * @macroname NO_MUTEX_OWNED
 *
 * @description
 * GET_PROCESS_MUTEX_STATE: no mutex.
 */
#define NO_MUTEX_OWNED          -2

/**
 * @macroname PREEMPTION_LOCK_MUTEX
 *
 * @description
 * The partition's preemption lock.
 */
#define PREEMPTION_LOCK_MUTEX   -3

/**
 * @typename LOCK_COUNT_TYPE
 *
 * @description
 * How many times a mutex is locked by its owner.
 */
typedef APEX_INTEGER     LOCK_COUNT_TYPE;

/**
 * @typename MUTEX_STATE_TYPE
 *
 * @description
 * Whether a mutex is owned.
 */
typedef enum {
   AVAILABLE = 0, /**< No process owns the mutex. */
   OWNED = 1 /**< A process owns the mutex. */
} MUTEX_STATE_TYPE;

/**
 * @typename MUTEX_STATUS_TYPE
 *
 * @description
 * The status of a mutex (GET_MUTEX_STATUS()).
 */
typedef struct {
   PROCESS_ID_TYPE       MUTEX_OWNER; /**< NULL_PROCESS_ID if AVAILABLE. */
   MUTEX_STATE_TYPE      MUTEX_STATE; /**< Whether the mutex is owned. */
   /**
    * The priority ceiling of the mutex.
    */
   PRIORITY_TYPE         MUTEX_PRIORITY;
   /**
    * How many times the owner has locked it.
    */
   LOCK_COUNT_TYPE       LOCK_COUNT;
   /**
    * The number of processes waiting.
    */
   WAITING_RANGE_TYPE    WAITING_PROCESSES;
} MUTEX_STATUS_TYPE;

/** @prototypes */
extern void CREATE_MUTEX (
      /*in */ const MUTEX_NAME_TYPE          MUTEX_NAME,
      /*in */ PRIORITY_TYPE            MUTEX_PRIORITY,
      /*in */ QUEUING_DISCIPLINE_TYPE  QUEUING_DISCIPLINE,
      /*out*/ MUTEX_ID_TYPE            *MUTEX_ID,
      /*out*/ RETURN_CODE_TYPE         *RETURN_CODE );

extern void ACQUIRE_MUTEX (
      /*in */ MUTEX_ID_TYPE            MUTEX_ID,
      /*in */ SYSTEM_TIME_TYPE         TIME_OUT,
      /*out*/ RETURN_CODE_TYPE         *RETURN_CODE );

extern void RELEASE_MUTEX (
      /*in */ MUTEX_ID_TYPE            MUTEX_ID,
      /*out*/ RETURN_CODE_TYPE         *RETURN_CODE );

extern void RESET_MUTEX (
      /*in */ MUTEX_ID_TYPE            MUTEX_ID,
      /*in */ PROCESS_ID_TYPE          PROCESS_ID,
      /*out*/ RETURN_CODE_TYPE         *RETURN_CODE );

extern void GET_MUTEX_ID (
      /*in */ const MUTEX_NAME_TYPE          MUTEX_NAME,
      /*out*/ MUTEX_ID_TYPE            *MUTEX_ID,
      /*out*/ RETURN_CODE_TYPE         *RETURN_CODE );

extern void GET_MUTEX_STATUS (
      /*in */ MUTEX_ID_TYPE            MUTEX_ID,
      /*out*/ MUTEX_STATUS_TYPE        *MUTEX_STATUS,
      /*out*/ RETURN_CODE_TYPE         *RETURN_CODE );

extern void GET_PROCESS_MUTEX_STATE (
      /*in */ PROCESS_ID_TYPE          PROCESS_ID,
      /*out*/ MUTEX_ID_TYPE            *MUTEX_ID,
      /*out*/ RETURN_CODE_TYPE         *RETURN_CODE );
/** @endprototypes */

#endif /* APEX_MUTEX */
#endif /* POK_NEEDS_ARINC653_MUTEX */
