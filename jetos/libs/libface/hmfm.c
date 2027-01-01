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
	The functions of <FACE/HMFM.h>. The health monitor of the kernel does
	the work: that of ARINC 653, which a POSIX partition has, too.
*/

/**
 * @file
 * The health monitoring of FACE for a POSIX partition: messages, faults of the
 * application, and the fault handler with the status of a fault.
 */

#include <errno.h>
#include <limits.h>
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <FACE/HMFM.h>
#include <types.h>
#include <core/error.h>
#include <core/syscall.h>
#include <msection.h>

/*
	MISRA C:2025 Rule 8.13 deviation (this file): the standard of FACE gives
	the types of the parameters, so a message that is only read has no
	const.
*/

_Static_assert(sizeof(pthread_t) <= sizeof(FACE_HMFM_THREAD_ID_TYPE),
               "the ID of a thread has no room for a pthread_t");

/*
	The function of the fault handler, NULL as long as
	FACE_HMFM_Create_Fault_Handler() has created none.
*/
static FACE_HMFM_FAULT_HANDLER_ENTRY_TYPE handler = NULL;

/**
 * @funcname handler_entry
 *
 * @description
 * The entry point of the fault handler: calls the function of the application
 * and then ends the thread until the next fault, for which the kernel starts it
 * here again. If more faults are waiting, that is at once.
 *
 * @globals
 * @table
 * @row{handler, FACE_HMFM_FAULT_HANDLER_ENTRY_TYPE, The function of the
 *   application}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call the function @p{handler}.
 * 2. Loop forever:
 *    1. Call @p pok_thread_stop(), ignoring its result.
 *
 * @calls
 * - `handler()` (indirect)
 * - pok_thread_stop()
 */
static void handler_entry(void)
{
    handler();
    for (;;) {
        // This ends the thread, so it doesn't return.
        (void) pok_thread_stop();
    }
}

/**
 * @funcname fault_code
 *
 * @description
 * Gives the FACE code for an error of the kernel. The configuration
 * (@p{HM_Table}) decides which kind of error the kernel reports. FACE has no
 * code for an error in the configuration of a partition: that is an illegal
 * request here.
 *
 * @params
 * @table
 * @row{kind, pok_error_kind_t, [in] The kind of the error.}
 * @endtable
 *
 * @return The code.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{code, FACE_HMFM_FAULT_CODE_TYPE, The code}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Depending on @p{kind}:
 *    1. Case @p{POK_ERROR_KIND_DEADLINE_MISSED}:
 *       1. Set @p code to @p{FACE_HMFM_DEADLINE_MISSED}.
 *    2. Case @p{POK_ERROR_KIND_APPLICATION_ERROR}:
 *       1. Set @p code to @p{FACE_HMFM_APPLICATION_ERROR}.
 *    3. Case @p{POK_ERROR_KIND_NUMERIC_ERROR}:
 *       1. Set @p code to @p{FACE_HMFM_NUMERIC_ERROR}.
 *    4. Case @p{POK_ERROR_KIND_STACK_OVERFLOW}:
 *       1. Set @p code to @p{FACE_HMFM_STACK_OVERFLOW}.
 *    5. Case @p{POK_ERROR_KIND_MEMORY_VIOLATION}:
 *       1. Set @p code to @p{FACE_HMFM_MEMORY_VIOLATION}.
 *    6. Case @p{POK_ERROR_KIND_HARDWARE_FAULT}:
 *       1. Set @p code to @p{FACE_HMFM_HARDWARE_FAULT}.
 *    7. Case @p{POK_ERROR_KIND_POWER_FAIL}:
 *       1. Set @p code to @p{FACE_HMFM_POWER_FAIL}.
 *    8. Otherwise (default):
 *       1. Set @p code to @p{FACE_HMFM_ILLEGAL_REQUEST}.
 * 2. Return @p code.
 *
 * @calls
 * None.
 */
static FACE_HMFM_FAULT_CODE_TYPE fault_code(pok_error_kind_t kind)
{
    FACE_HMFM_FAULT_CODE_TYPE code;

    switch (kind) {
    case POK_ERROR_KIND_DEADLINE_MISSED:
        code = FACE_HMFM_DEADLINE_MISSED;
        break;
    case POK_ERROR_KIND_APPLICATION_ERROR:
        code = FACE_HMFM_APPLICATION_ERROR;
        break;
    case POK_ERROR_KIND_NUMERIC_ERROR:
        code = FACE_HMFM_NUMERIC_ERROR;
        break;
    case POK_ERROR_KIND_STACK_OVERFLOW:
        code = FACE_HMFM_STACK_OVERFLOW;
        break;
    case POK_ERROR_KIND_MEMORY_VIOLATION:
        code = FACE_HMFM_MEMORY_VIOLATION;
        break;
    case POK_ERROR_KIND_HARDWARE_FAULT:
        code = FACE_HMFM_HARDWARE_FAULT;
        break;
    case POK_ERROR_KIND_POWER_FAIL:
        code = FACE_HMFM_POWER_FAIL;
        break;
    default:
        code = FACE_HMFM_ILLEGAL_REQUEST;
        break;
    }

    return code;
}

/**
 * @funcname thread_id
 *
 * @description
 * Gives the ID of a thread as FACE has it: the bytes of its pthread_t, then
 * zeros. So memcpy() gives the application the pthread_t.
 *
 * @params
 * @table
 * @row{id, pok_thread_id_t, [in] The ID that the kernel has for the thread.}
 * @endtable
 *
 * @return The ID.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{thread, const pthread_t, The ID of POSIX}
 * @row{result, FACE_HMFM_THREAD_ID_TYPE, The result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p{thread.__id} to @p id.
 * 2. Set @p result to 0.
 * 3. Call @p memcpy() with the arguments the address of @p result, the address
 *    of @p thread and @p{sizeof(thread)}, ignoring its result.
 * 4. Return @p result.
 *
 * @calls
 * - memcpy()
 */
static FACE_HMFM_THREAD_ID_TYPE thread_id(pok_thread_id_t id)
{
    const pthread_t thread = { .__id = id };
    FACE_HMFM_THREAD_ID_TYPE result = 0U;

	/*
	MISRA C:2025 Rule 21.15 deviation: FACE has a number for the ID, and
	POSIX a type of the system, so only the bytes can be the same.
	*/
    (void) memcpy(&result, &thread, sizeof(thread));

    return result;
}

/**
 * @funcname FACE_HMFM_Initialize
 *
 * @description
 * Prepares the health monitoring for the partition (FACE). There is nothing to
 * do: the health monitor of the kernel works from the start of the module. So
 * the other functions also work without this one.
 *
 * @params
 * @table
 * @row{return_code, FACE_HMFM_RETURN_CODE_TYPE *, [out] Where the result is
 *   stored: FACE_HMFM_NO_ERROR.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p{*return_code} to @p{FACE_HMFM_NO_ERROR}.
 *
 * @calls
 * None.
 */
void FACE_HMFM_Initialize(FACE_HMFM_RETURN_CODE_TYPE *return_code)
{
    *return_code = FACE_HMFM_NO_ERROR;
}

/**
 * @funcname FACE_HMFM_Create_Fault_Handler
 *
 * @description
 * Creates the fault handler of the partition (FACE): a thread that runs when an
 * error happens in another thread and the configuration leaves it to the
 * partition (@p{Level="PROCESS"} in @p{HM_Table}). It runs before all other
 * threads, and none of them can stop it or change its priority. It works as
 * soon as it is created.
 *
 * It is the same as the error handler of ARINC 653, so a partition can have
 * only one of the two. An ARINC 653 partition can create it only before its
 * mode is @p{NORMAL}.
 *
 * @params
 * @table
 * @row{entry_point, FACE_HMFM_FAULT_HANDLER_ENTRY_TYPE, [in] The function that
 *   it runs.}
 * @row{stack_size, FACE_HMFM_STACK_SIZE_TYPE, [in] The size of its stack, at
 *   least PTHREAD_STACK_MIN.}
 * @row{return_code, FACE_HMFM_RETURN_CODE_TYPE *, [out] Where the result is
 *   stored: FACE_HMFM_NO_ERROR, FACE_HMFM_NO_ACTION (there is one already),
 *   FACE_HMFM_INVALID_CONFIG (no function, or the stack is too small or too
 *   large) or FACE_HMFM_INVALID_MODE.}
 * @endtable
 *
 * @globals
 * @table
 * @row{handler, FACE_HMFM_FAULT_HANDLER_ENTRY_TYPE, The function of the
 *   fault handler}
 * @endtable
 *
 * @locals
 * @table
 * @row{section, static msection_t, The critical section for @p{handler}}
 * @row{code, FACE_HMFM_RETURN_CODE_TYPE, The result}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p msection_enter() with the address of @p section.
 * 2. If @p{handler} is not NULL:
 *    1. Set @p code to @p{FACE_HMFM_NO_ACTION}.
 * 3. Otherwise, if @p entry_point is NULL or @p stack_size is less than
 *    @p{(FACE_HMFM_STACK_SIZE_TYPE) PTHREAD_STACK_MIN}:
 *    1. Set @p code to @p{FACE_HMFM_INVALID_CONFIG}.
 * 4. Otherwise:
 *    1. Set @p{handler} to @p entry_point.
 *    2. Depending on the result of @p pok_error_thread_create() with the
 *       arguments @p stack_size and the address of @p{handler_entry}:
 *       1. Case @p{EOK}:
 *          1. Set @p code to @p{FACE_HMFM_NO_ERROR}.
 *       2. Case @p{EEXIST}:
 *          1. Set @p code to @p{FACE_HMFM_NO_ACTION}.
 *       3. Case @p{EPERM}:
 *          1. Set @p code to @p{FACE_HMFM_INVALID_MODE}.
 *       4. Otherwise (default):
 *          1. Set @p code to @p{FACE_HMFM_INVALID_CONFIG}.
 *    3. If @p code is not equal to @p{FACE_HMFM_NO_ERROR}:
 *       1. Set @p{handler} to NULL.
 * 5. Call @p msection_leave() with the address of @p section.
 * 6. Set @p{*return_code} to @p code.
 *
 * @calls
 * - msection_enter()
 * - pok_error_thread_create()
 * - msection_leave()
 */
void FACE_HMFM_Create_Fault_Handler(
    FACE_HMFM_FAULT_HANDLER_ENTRY_TYPE entry_point,
    FACE_HMFM_STACK_SIZE_TYPE stack_size,
    FACE_HMFM_RETURN_CODE_TYPE *return_code)
{
    static msection_t section = {
        .owner = JET_THREAD_ID_NONE,
        .msection_kernel_flags = 0U
    };
    FACE_HMFM_RETURN_CODE_TYPE code;

    msection_enter(&section);
    if (handler != NULL) {
        code = FACE_HMFM_NO_ACTION;
    } else if ((entry_point == NULL) ||
               (stack_size < (FACE_HMFM_STACK_SIZE_TYPE) PTHREAD_STACK_MIN)) {
        code = FACE_HMFM_INVALID_CONFIG;
    } else {
        // The fault handler may run as soon as it is created.
        handler = entry_point;
	/*
	MISRA C:2025 Rule 11.1 deviation: the kernel takes the entry point of a
	process as an address.
	*/
        switch (pok_error_thread_create(stack_size, (void *) handler_entry)) {
        case EOK:
            code = FACE_HMFM_NO_ERROR;
            break;
        case EEXIST:
            // It has the error handler of ARINC 653.
            code = FACE_HMFM_NO_ACTION;
            break;
        case EPERM:
            code = FACE_HMFM_INVALID_MODE;
            break;
        default:
            code = FACE_HMFM_INVALID_CONFIG;
            break;
        }
        if (code != FACE_HMFM_NO_ERROR) {
            handler = NULL;
        }
    }
    msection_leave(&section);

    *return_code = code;
}

/**
 * @funcname FACE_HMFM_Report_Application_Message
 *
 * @description
 * Gives a message to the health monitor (FACE), which writes it to the console
 * with the name of the partition. It is no fault: the fault handler doesn't
 * run, and the calling thread goes on.
 *
 * @params
 * @table
 * @row{fault, FACE_HMFM_FAULT_MESSAGE_ADDRESS_TYPE, [in] The message.}
 * @row{length, FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE, [in] Its length, from 0 to
 *   FACE_HMFM_FAULT_MESSAGE_MAXIMUM_SIZE.}
 * @row{return_code, FACE_HMFM_RETURN_CODE_TYPE *, [out] Where the result is
 *   stored: FACE_HMFM_NO_ERROR or FACE_HMFM_INVALID_PARAM (the length or the
 *   address is wrong).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If the result of @p pok_error_report_application_message() with the
 *    arguments @p fault and @p{(size_t) length} is equal to @p{EOK}:
 *    1. Set @p{*return_code} to @p{FACE_HMFM_NO_ERROR}.
 * 2. Otherwise:
 *    1. Set @p{*return_code} to @p{FACE_HMFM_INVALID_PARAM}.
 *
 * @calls
 * - pok_error_report_application_message()
 */
void FACE_HMFM_Report_Application_Message(
    FACE_HMFM_FAULT_MESSAGE_ADDRESS_TYPE fault,
    FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE length,
    FACE_HMFM_RETURN_CODE_TYPE *return_code)
{
    // As a size_t, a negative length is too long for the kernel.
    if (pok_error_report_application_message(fault, (size_t) length) == EOK) {
        *return_code = FACE_HMFM_NO_ERROR;
    } else {
        *return_code = FACE_HMFM_INVALID_PARAM;
    }
}

/**
 * @funcname FACE_HMFM_Get_Fault_Status
 *
 * @description
 * Gives the fault handler the next fault (FACE): its kind, the thread that it
 * is in, the address and the message. The fault is then handled.
 *
 * @params
 * @table
 * @row{fault, FACE_HMFM_FAULT_STATUS_TYPE *, [out] Where the fault is stored.}
 * @row{return_code, FACE_HMFM_RETURN_CODE_TYPE *, [out] Where the result is
 *   stored: FACE_HMFM_NO_ERROR, FACE_HMFM_NO_ACTION (there is no fault) or
 *   FACE_HMFM_INVALID_CONFIG (the calling thread isn't the fault handler, or
 *   nothing can be stored at @p{fault}).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{status, pok_error_status_t, The error that the kernel reports}
 * @row{error, int32_t, The result of the kernel}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p error to @p{EFAULT}.
 * 2. If @p fault is not NULL:
 *    1. Call @p pok_error_get() with the arguments the address of @p status and
 *       @p{fault->MESSAGE}, and store the result in @p error.
 * 3. Depending on @p{error}:
 *    1. Case @p{EOK}:
 *       1. Call @p fault_code() with the argument @p status.error_kind, and
 *          store the result in @p{fault->CODE}.
 *       2. Set @p{fault->LENGTH} to @p status.msg_size.
 *       3. Call @p thread_id() with the argument @p status.failed_thread, and
 *          store the result in @p{fault->FAILED_THREAD_ID}.
 *       4. Set @p{fault->FAILED_ADDRESS} to @p status.failed_addr.
 *       5. Set @p{*return_code} to @p{FACE_HMFM_NO_ERROR}.
 *    2. Case @p{ENOMSG}:
 *       1. Set @p{*return_code} to @p{FACE_HMFM_NO_ACTION}.
 *    3. Otherwise (default):
 *       1. Set @p{*return_code} to @p{FACE_HMFM_INVALID_CONFIG}.
 *
 * @calls
 * - pok_error_get()
 * - fault_code()
 * - thread_id()
 */
void FACE_HMFM_Get_Fault_Status(FACE_HMFM_FAULT_STATUS_TYPE *fault,
                                FACE_HMFM_RETURN_CODE_TYPE *return_code)
{
    pok_error_status_t status;
    int32_t error = EFAULT;

    if (fault != NULL) {
        error = pok_error_get(&status, fault->MESSAGE);
    }

    switch (error) {
    case EOK:
        fault->CODE = fault_code(status.error_kind);
        fault->LENGTH = (FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE) status.msg_size;
        fault->FAILED_THREAD_ID = thread_id(status.failed_thread);
	/*
	MISRA C:2025 Rule 11.6 deviation: the kernel gives the address as a
	number.
	*/
        fault->FAILED_ADDRESS = (void *) status.failed_addr;
        *return_code = FACE_HMFM_NO_ERROR;
        break;
    case ENOMSG:
        *return_code = FACE_HMFM_NO_ACTION;
        break;
    default:
        *return_code = FACE_HMFM_INVALID_CONFIG;
        break;
    }
}

/**
 * @funcname FACE_HMFM_Raise_Application_Fault
 *
 * @description
 * Raises a fault of the application (FACE). The fault handler runs at once and
 * gets the message. If there is none, or if it raises the fault itself, the
 * health monitor does what the configuration says (@p{HM_Table}): the function
 * only returns if that is to ignore the fault.
 *
 * @params
 * @table
 * @row{code, FACE_HMFM_FAULT_CODE_TYPE, [in] The kind of the fault, always
 *   FACE_HMFM_APPLICATION_ERROR.}
 * @row{msg, FACE_HMFM_FAULT_MESSAGE_ADDRESS_TYPE, [in] The message.}
 * @row{length, FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE, [in] Its length, from 0 to
 *   FACE_HMFM_FAULT_MESSAGE_MAXIMUM_SIZE.}
 * @row{return_code, FACE_HMFM_RETURN_CODE_TYPE *, [out] Where the result is
 *   stored: FACE_HMFM_NO_ERROR or FACE_HMFM_INVALID_PARAM (another kind, or
 *   the length or the address is wrong).}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p code is not equal to @p{FACE_HMFM_APPLICATION_ERROR}:
 *    1. Set @p{*return_code} to @p{FACE_HMFM_INVALID_PARAM}.
 * 2. Otherwise, if the result of @p pok_error_raise_application_error() with
 *    the arguments @p msg and @p{(size_t) length} is equal to @p{EOK}:
 *    1. Set @p{*return_code} to @p{FACE_HMFM_NO_ERROR}.
 * 3. Otherwise:
 *    1. Set @p{*return_code} to @p{FACE_HMFM_INVALID_PARAM}.
 *
 * @calls
 * - pok_error_raise_application_error()
 */
void FACE_HMFM_Raise_Application_Fault(
    FACE_HMFM_FAULT_CODE_TYPE code,
    FACE_HMFM_FAULT_MESSAGE_ADDRESS_TYPE msg,
    FACE_HMFM_FAULT_MESSAGE_SIZE_TYPE length,
    FACE_HMFM_RETURN_CODE_TYPE *return_code)
{
    if (code != FACE_HMFM_APPLICATION_ERROR) {
        *return_code = FACE_HMFM_INVALID_PARAM;
    } else if (pok_error_raise_application_error(msg, (size_t) length) == EOK) {
        *return_code = FACE_HMFM_NO_ERROR;
    } else {
        // Nothing was raised. A negative length is too long as a size_t.
        *return_code = FACE_HMFM_INVALID_PARAM;
    }
}
