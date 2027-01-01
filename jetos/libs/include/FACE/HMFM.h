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
	The <FACE/HMFM.h> header of libface: the health monitoring and fault
	management for a POSIX partition, as appendix F of the FACE Technical
	Standard 3.2 has it. The names, the types and the order of the constants
	are those of the standard.
*/
#ifndef LIBJET_FACE_HMFM_H
#define LIBJET_FACE_HMFM_H

#include <stdint.h>

/**
 * @typename FACE_HMFM_long
 *
 * @description
 * A signed number of 32 bits.
 */
typedef int32_t FACE_HMFM_long;

/**
 * @typename FACE_HMFM_unsigned_long
 *
 * @description
 * An unsigned number of 32 bits.
 */
typedef uint32_t FACE_HMFM_unsigned_long;

/**
 * @typename FACE_HMFM_char
 *
 * @description
 * A byte of a message.
 */
typedef int8_t FACE_HMFM_char;

/**
 * @typename FACE_HMFM_RETURN_CODE_TYPE
 *
 * @description
 * The result of a function.
 */
typedef enum {
    FACE_HMFM_NO_ERROR, /**< The function has done what it is for. */
    FACE_HMFM_NO_ACTION, /**< There was nothing to do. */
    /** Something is missing. No function returns it. */
    FACE_HMFM_NOT_AVAILABLE,
    FACE_HMFM_INVALID_PARAM, /**< An argument is wrong. */
    /** The configuration or the calling thread is wrong. */
    FACE_HMFM_INVALID_CONFIG,
    FACE_HMFM_INVALID_MODE, /**< The partition is in the wrong mode. */
    FACE_HMFM_TIMED_OUT /**< The time is over. No function returns it. */
} FACE_HMFM_RETURN_CODE_TYPE;

/**
 * @typename FACE_HMFM_SYSTEM_ADDRESS_TYPE
 *
 * @description
 * An address in the partition.
 */
typedef void *FACE_HMFM_SYSTEM_ADDRESS_TYPE;

/**
 * @typename FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE
 *
 * @description
 * The length of a message in bytes.
 */
typedef FACE_HMFM_long FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE;

/**
 * @typename FACE_HMFM_FAULT_MESSAGE_ADDRESS_TYPE
 *
 * @description
 * The address of a message.
 */
typedef void *FACE_HMFM_FAULT_MESSAGE_ADDRESS_TYPE;

/**
 * @typename FACE_HMFM_THREAD_ID_TYPE
 *
 * @description
 * The ID of a thread: the bytes of its pthread_t, then zeros.
 */
typedef uintptr_t FACE_HMFM_THREAD_ID_TYPE;

/**
 * @macroname FACE_HMFM_FAULT_MESSAGE_MAXIMUM_SIZE
 *
 * @description
 * The most bytes that a message can have, as the standard says.
 */
#define FACE_HMFM_FAULT_MESSAGE_MAXIMUM_SIZE ((FACE_HMFM_long) 128)

/**
 * @typename FACE_HMFM_STACK_SIZE_TYPE
 *
 * @description
 * The size of a stack in bytes.
 */
typedef FACE_HMFM_unsigned_long FACE_HMFM_STACK_SIZE_TYPE;

/**
 * @typename FACE_HMFM_FAULT_MESSAGE_TYPE
 *
 * @description
 * The memory for a message.
 */
typedef FACE_HMFM_char
    FACE_HMFM_FAULT_MESSAGE_TYPE[FACE_HMFM_FAULT_MESSAGE_MAXIMUM_SIZE];

/**
 * @typename FACE_HMFM_FAULT_CODE_TYPE
 *
 * @description
 * The kind of a fault.
 */
typedef enum {
    /** A process of ARINC 653 has missed its deadline. */
    FACE_HMFM_DEADLINE_MISSED,
    FACE_HMFM_APPLICATION_ERROR, /**< The application has raised the fault. */
    /** A wrong calculation, such as a division by zero. */
    FACE_HMFM_NUMERIC_ERROR,
    FACE_HMFM_ILLEGAL_REQUEST, /**< A wrong instruction or system call. */
    FACE_HMFM_STACK_OVERFLOW, /**< A stack is full. */
    /** An address that the partition may not use. */
    FACE_HMFM_MEMORY_VIOLATION,
    FACE_HMFM_HARDWARE_FAULT, /**< A fault of the hardware. */
    FACE_HMFM_POWER_FAIL /**< A failure of the power. */
} FACE_HMFM_FAULT_CODE_TYPE;

/**
 * @typename FACE_HMFM_FAULT_STATUS_TYPE
 *
 * @description
 * What the fault handler gets to know about a fault.
 */
typedef struct {
    FACE_HMFM_FAULT_CODE_TYPE CODE; /**< Its kind. */
    FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE LENGTH; /**< The length of MESSAGE. */
    /** The thread that it is in. */
    FACE_HMFM_THREAD_ID_TYPE FAILED_THREAD_ID;
    /** The address where it is, NULL if it has none. */
    FACE_HMFM_SYSTEM_ADDRESS_TYPE FAILED_ADDRESS;
    FACE_HMFM_FAULT_MESSAGE_TYPE MESSAGE; /**< Its message. */
} FACE_HMFM_FAULT_STATUS_TYPE;

/**
 * @typename FACE_HMFM_FAULT_HANDLER_ENTRY_TYPE
 *
 * @description
 * The function of the fault handler. It has no parameters and no result.
 */
typedef void (*FACE_HMFM_FAULT_HANDLER_ENTRY_TYPE)(void);

/** @prototypes */

// Prepares the health monitoring. Stores NO_ERROR.
void FACE_HMFM_Initialize(FACE_HMFM_RETURN_CODE_TYPE *return_code);

/*
	Creates the fault handler, the thread that runs entry_point() for each
	fault. Stores NO_ERROR, NO_ACTION if there is one already,
	INVALID_CONFIG if it can't be created, or INVALID_MODE.
*/
void FACE_HMFM_Create_Fault_Handler(
    FACE_HMFM_FAULT_HANDLER_ENTRY_TYPE entry_point,
    FACE_HMFM_STACK_SIZE_TYPE stack_size,
    FACE_HMFM_RETURN_CODE_TYPE *return_code);

/*
	Gives a message of at most 128 bytes to the health monitor. Stores
	NO_ERROR, or INVALID_PARAM if its length or its address is wrong.
*/
void FACE_HMFM_Report_Application_Message(
    FACE_HMFM_FAULT_MESSAGE_ADDRESS_TYPE fault,
    FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE length,
    FACE_HMFM_RETURN_CODE_TYPE *return_code);

/*
	Gives the fault handler the next fault. Stores NO_ERROR, NO_ACTION if
	there is none, or INVALID_CONFIG if another thread calls it.
*/
void FACE_HMFM_Get_Fault_Status(FACE_HMFM_FAULT_STATUS_TYPE *fault,
                                FACE_HMFM_RETURN_CODE_TYPE *return_code);

/*
	Raises a fault of the application. Stores NO_ERROR, or INVALID_PARAM if
	code isn't APPLICATION_ERROR or the message is wrong.
*/
void FACE_HMFM_Raise_Application_Fault(
    FACE_HMFM_FAULT_CODE_TYPE code,
    FACE_HMFM_FAULT_MESSAGE_ADDRESS_TYPE msg,
    FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE length,
    FACE_HMFM_RETURN_CODE_TYPE *return_code);

/** @endprototypes */

#endif /* LIBJET_FACE_HMFM_H */
