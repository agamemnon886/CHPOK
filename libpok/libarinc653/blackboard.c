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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions; U suffixes for
 * unsigned constants; discarded results are cast to void; operands of the
 * same essential type; the name is copied with strncpy(), so a shorter
 * name isn't read past its end.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: operands of
 * mixed precedence are parenthesized; deviations are documented where a
 * guideline can't be followed. Long lines are wrapped at 80 columns.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: name
 * parameters and the message parameter of the send or write service are
 * const (they are only read), so callers can pass string literals and
 * const data.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-06: moved from libpok/arinc653/ to
 * libpok/libarinc653/; it includes <strings.h> for strncasecmp(), which
 * is declared there, no longer in <string.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the services map the error numbers
 * of POSIX that the kernel returns (<errno.h>), instead of the POK_ERRNO_*
 * codes, to the same return codes of ARINC 653; the results of the kernel are
 * int32_t instead of pok_ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators; if and else instead of the conditional operator.
 */

/**
 * @file
 * ARINC 653 blackboards (intra-partition communication): CREATE_BLACKBOARD,
 * DISPLAY_BLACKBOARD, READ_BLACKBOARD, CLEAR_BLACKBOARD, GET_BLACKBOARD_ID
 * and GET_BLACKBOARD_STATUS.
 */

#include <config.h>

#ifdef POK_NEEDS_ARINC653_BLACKBOARD

#include "blackboard.h"

#include <arinc653/types.h>
#include <arinc653/blackboard.h>
#include <utils.h>

#include <kernel_shared_data.h>
#include <core/assert_os.h>

#include <string.h>
#include <strings.h>
#include "arinc_alloc.h"
#include <arinc_config.h>
#include "arinc_process_queue.h"

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): the allocator returns its
 * memory as a pointer to void, which is converted to the type of the object
 * allocated; the kernel passes message addresses to waiting processes as
 * pointers to void.
 * MISRA C:2025 Rule 18.4 deviation (this file): thread and object IDs are
 * the index of an element, computed as the difference between its address
 * and the start of its array.
 */

static size_t nblackboards_used = 0;

/**
 * @funcname find_blackboard
 *
 * @description
 * Finds a blackboard by name (case insensitive).
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name.}
 * @endtable
 *
 * @return The blackboard, or NULL if there is none.
 *
 * @globals
 * @table
 * @row{arinc_blackboards, arinc_blackboard_t *, The blackboards of the
 *   partition}
 * @row{nblackboards_used, size_t, The number of blackboards created}
 * @endtable
 *
 * @locals
 * @table
 * @row{blackboard, arinc_blackboard_t *, The blackboard}
 * @row{i, size_t, The index of a blackboard}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p nblackboards_used,
 *    repeat (after each pass: increment @p i):
 *    1. Set @p blackboard to the address of @p{arinc_blackboards[i]}.
 *    2. If @p{strncasecmp(blackboard->blackboard_name, name, MAX_NAME_LENGTH)}
 *       is equal to @p 0:
 *       1. Return @p blackboard.
 * 2. Return @p NULL.
 *
 * @calls
 * - strncasecmp()
 */
static arinc_blackboard_t* find_blackboard(const char* name)
{
   for(size_t i = 0U; i < nblackboards_used; i++)
   {
      arinc_blackboard_t* blackboard = &arinc_blackboards[i];
      if(strncasecmp(blackboard->blackboard_name, name, MAX_NAME_LENGTH) == 0) {
         return blackboard;
      }
   }

   return NULL;
}


/**
 * @funcname CREATE_BLACKBOARD
 *
 * @description
 * Creates a blackboard (ARINC 653 service), not in NORMAL mode: its message
 * memory comes from the message allocator.
 *
 * @params
 * @table
 * @row{BLACKBOARD_NAME, const BLACKBOARD_NAME_TYPE, [in] The name.}
 * @row{MAX_MESSAGE_SIZE, MESSAGE_SIZE_TYPE, [in] The maximum size of the
 *   message.}
 * @row{BLACKBOARD_ID, BLACKBOARD_ID_TYPE *, [out] Where its ID is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_MODE, NO_ACTION (the name exists), INVALID_CONFIG (too
 *   many or no memory) or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_blackboards, arinc_blackboard_t *, The blackboards of the
 *   partition}
 * @row{arinc_config_nblackboards, size_t, The maximum number of blackboards
 *   (configuration)}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @row{nblackboards_used, size_t, The number of blackboards created}
 * @endtable
 *
 * @locals
 * @table
 * @row{blackboard, arinc_blackboard_t *, The new blackboard}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p kshd.partition_mode is equal to @p{POK_PARTITION_MODE_NORMAL}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_MODE}.
 *    2. Return.
 * 2. If @p{find_blackboard(BLACKBOARD_NAME)} is not NULL:
 *    1. Set @p{*RETURN_CODE} to @p{NO_ACTION}.
 *    2. Return.
 * 3. If @p nblackboards_used is equal to @p{arinc_config_nblackboards}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *    2. Return.
 * 4. If @p MAX_MESSAGE_SIZE is less than or equal to @p 0 or
 *    @p MAX_MESSAGE_SIZE is greater than @p{SYSTEM_LIMIT_MESSAGE_SIZE}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 5. Set @p blackboard to the address of
 *    @p{arinc_blackboards[nblackboards_used]}.
 * 6. Set @p{blackboard->max_message_size} to @p MAX_MESSAGE_SIZE.
 * 7. Call @p arinc_alloc() with the arguments @p{blackboard->max_message_size}
 *    and @p{__alignof__(int32_t)}, and store the result in
 *    @p{blackboard->message}.
 * 8. If @p{blackboard->message} is NULL:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *    2. Return.
 * 9. Call @p strncpy() with the arguments @p{blackboard->blackboard_name},
 *    @p BLACKBOARD_NAME and @p{MAX_NAME_LENGTH}.
 * 10. Set @p{blackboard->message_size} to @p 0.
 * 11. Call @p msection_init() with the address of @p{blackboard->section}.
 * 12. Call @p msection_wq_init() with the address of
 *     @p{blackboard->process_queue}.
 * 13. Set @p{*BLACKBOARD_ID} to @p{nblackboards_used + 1U}.
 * 14. Increment @p nblackboards_used.
 * 15. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - find_blackboard()
 * - arinc_alloc()
 * - strncpy()
 * - msection_init()
 * - msection_wq_init()
 */
void CREATE_BLACKBOARD (
       /*in */ const BLACKBOARD_NAME_TYPE     BLACKBOARD_NAME,
       /*in */ MESSAGE_SIZE_TYPE        MAX_MESSAGE_SIZE,
       /*out*/ BLACKBOARD_ID_TYPE       *BLACKBOARD_ID,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{
   if(kshd.partition_mode == POK_PARTITION_MODE_NORMAL) {
      // Cannot create blackboard in NORMAL mode
      *RETURN_CODE = INVALID_MODE;
      return;
   }

   if(find_blackboard(BLACKBOARD_NAME) != NULL) {
      // Blackboard with given name already exists.
      *RETURN_CODE = NO_ACTION;
      return;
   }

   if(nblackboards_used == arinc_config_nblackboards) {
      // Too many blackboards
      *RETURN_CODE = INVALID_CONFIG;
      return;
   }

   if((MAX_MESSAGE_SIZE <= 0)
      || (MAX_MESSAGE_SIZE > SYSTEM_LIMIT_MESSAGE_SIZE)) {
      // Message size is non-positive or too high.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_blackboard_t* blackboard = &arinc_blackboards[nblackboards_used];

   blackboard->max_message_size = MAX_MESSAGE_SIZE;

   // Optimize message for copiing.
   blackboard->message = arinc_alloc(blackboard->max_message_size, __alignof__(int32_t));

   if(blackboard->message == NULL)
   {
      // Failed to allocate message.
      *RETURN_CODE = INVALID_CONFIG;
      return;
   }

   // The name may be shorter than MAX_NAME_LENGTH: don't read past its end.
   (void) strncpy(blackboard->blackboard_name, BLACKBOARD_NAME,
                  MAX_NAME_LENGTH);
   blackboard->message_size = 0;
   msection_init(&blackboard->section);
   msection_wq_init(&blackboard->process_queue);

   *BLACKBOARD_ID = nblackboards_used + 1U;// Avoid 0 value.

   nblackboards_used++;

   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname DISPLAY_BLACKBOARD
 *
 * @description
 * Displays a message on a blackboard (ARINC 653 service): the processes waiting
 * on it receive the message and are released.
 *
 * @params
 * @table
 * @row{BLACKBOARD_ID, BLACKBOARD_ID_TYPE, [in] The blackboard.}
 * @row{MESSAGE_ADDR, const APEX_BYTE *, [in] The message.}
 * @row{LENGTH, MESSAGE_SIZE_TYPE, [in] Its length.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_blackboards, arinc_blackboard_t *, The blackboards of the
 *   partition}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @row{nblackboards_used, size_t, The number of blackboards created}
 * @endtable
 *
 * @locals
 * @table
 * @row{blackboard, arinc_blackboard_t *, The blackboard}
 * @row{t, pok_thread_id_t, A waiting process}
 * @row{w_dest, char *, Its buffer}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p BLACKBOARD_ID is less than or equal to @p 0 or
 *    @p{(size_t)BLACKBOARD_ID} is greater than @p{nblackboards_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p blackboard to the address of
 *    @p{arinc_blackboards[BLACKBOARD_ID - 1]}.
 * 3. If @p LENGTH is less than or equal to @p 0 or @p LENGTH is greater than
 *    @p{blackboard->max_message_size}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 4. Call @p msection_enter() with the address of @p{blackboard->section}.
 * 5. Call @p memcpy() with the arguments @p{blackboard->message},
 *    @p MESSAGE_ADDR and @p LENGTH.
 * 6. Set @p{blackboard->message_size} to @p LENGTH.
 * 7. If
 *    @p{msection_wq_notify(&blackboard->section, &blackboard->process_queue,}
 *    @p{TRUE)} is equal to @p{EOK}:
 *    1. Set @p t to @p{blackboard->process_queue.first}.
 *    2. Repeat the following while @p t is not equal to @p{JET_THREAD_ID_NONE}
 *       (at least once):
 *       1. Set @p w_dest to @p{kshd.tshd[t].wq_buffer.dst}.
 *       2. Call @p memcpy() with the arguments @p w_dest,
 *          @p{blackboard->message} and @p{blackboard->message_size}.
 *       3. Set @p{kshd.tshd[t].wq_len} to @p{blackboard->message_size}.
 *       4. Call @p msection_wq_del() with the arguments the address of
 *          @p{blackboard->process_queue} and @p t.
 *       5. Set @p t to @p{blackboard->process_queue.first}.
 * 8. Call @p msection_leave() with the address of @p{blackboard->section}.
 * 9. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - msection_enter()
 * - memcpy()
 * - msection_wq_notify()
 * - msection_wq_del()
 * - msection_leave()
 */
void DISPLAY_BLACKBOARD (
       /*in */ BLACKBOARD_ID_TYPE       BLACKBOARD_ID,
       /*in */ const APEX_BYTE *       MESSAGE_ADDR,       /* by reference */
       /*in */ MESSAGE_SIZE_TYPE        LENGTH,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{
   if ((BLACKBOARD_ID <= 0) || ((size_t)BLACKBOARD_ID > nblackboards_used)) {
      // Incorrect blackboard identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_blackboard_t* blackboard = &arinc_blackboards[BLACKBOARD_ID - 1];

   if((LENGTH <= 0) || (LENGTH > blackboard->max_message_size)) {
      // LENGTH is non-positive or too big.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   msection_enter(&blackboard->section);

   (void) memcpy(blackboard->message, MESSAGE_ADDR, LENGTH);
   blackboard->message_size = LENGTH;

   if(msection_wq_notify(&blackboard->section, &blackboard->process_queue, TRUE)
      == EOK) {
      // There are processes waiting on an empty blackboard.
      // We are already woken up them.
      pok_thread_id_t t = blackboard->process_queue.first;

      do {
         char* w_dest = kshd.tshd[t].wq_buffer.dst;
         (void) memcpy(w_dest, blackboard->message, blackboard->message_size);
         kshd.tshd[t].wq_len = blackboard->message_size;

         msection_wq_del(&blackboard->process_queue, t);

         t = blackboard->process_queue.first;
      } while(t != JET_THREAD_ID_NONE);
   }

   msection_leave(&blackboard->section);
   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname READ_BLACKBOARD
 *
 * @description
 * Reads the message of a blackboard (ARINC 653 service); if it is empty, the
 * process waits up to a time-out (released in priority, then FIFO order).
 *
 * @params
 * @table
 * @row{BLACKBOARD_ID, BLACKBOARD_ID_TYPE, [in] The blackboard.}
 * @row{TIME_OUT, SYSTEM_TIME_TYPE, [in] The time-out (0: no wait).}
 * @row{MESSAGE_ADDR, MESSAGE_ADDR_TYPE, [out] Where the message is stored.}
 * @row{LENGTH, MESSAGE_SIZE_TYPE *, [out] Where its length is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_PARAM, NOT_AVAILABLE, INVALID_MODE (waiting isn't
 *   allowed) or TIMED_OUT.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_blackboards, arinc_blackboard_t *, The blackboards of the
 *   partition}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @row{nblackboards_used, size_t, The number of blackboards created}
 * @endtable
 *
 * @locals
 * @table
 * @row{blackboard, arinc_blackboard_t *, The blackboard}
 * @row{t, pok_thread_id_t, The current process}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p BLACKBOARD_ID is less than or equal to @p 0 or
 *    @p{(size_t)BLACKBOARD_ID} is greater than @p{nblackboards_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p blackboard to the address of
 *    @p{arinc_blackboards[BLACKBOARD_ID - 1]}.
 * 3. Call @p msection_enter() with the address of @p{blackboard->section}.
 * 4. If @p{blackboard->message_size} is greater than @p 0:
 *    1. Call @p memcpy() with the arguments @p MESSAGE_ADDR,
 *       @p{blackboard->message} and @p{blackboard->message_size}.
 *    2. Set @p{*LENGTH} to @p{blackboard->message_size}.
 *    3. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 * 5. Otherwise, if @p TIME_OUT is equal to @p 0:
 *    1. Set @p{*LENGTH} to @p 0.
 *    2. Set @p{*RETURN_CODE} to @p{NOT_AVAILABLE}.
 * 6. Otherwise:
 *    1. Set @p t to @p kshd.current_thread_id.
 *    2. Set @p{kshd.tshd[t].wq_buffer.dst} to @p MESSAGE_ADDR.
 *    3. Call @p arinc_process_queue_add_common() with the arguments the address
 *       of @p{blackboard->process_queue} and @p{PRIORITY}.
 *    4. Depending on @p{msection_wait(&blackboard->section, TIME_OUT)}:
 *       1. Case @p{EOK}:
 *          1. Set @p{*LENGTH} to @p{kshd.tshd[t].wq_len}.
 *          2. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *          3. Leave the switch.
 *       2. Case @p{EDEADLK} or @p{ECANCELED}:
 *          1. Call @p msection_wq_del() with the arguments the address of
 *             @p{blackboard->process_queue} and @p t.
 *          2. Set @p{*LENGTH} to @p 0.
 *          3. Set @p{*RETURN_CODE} to @p{INVALID_MODE}.
 *          4. Leave the switch.
 *       3. Case @p{ETIMEDOUT}:
 *          1. Call @p msection_wq_del() with the arguments the address of
 *             @p{blackboard->process_queue} and @p t.
 *          2. Set @p{*LENGTH} to @p 0.
 *          3. Set @p{*RETURN_CODE} to @p{TIMED_OUT}.
 *          4. Leave the switch.
 *       4. Otherwise (default):
 *          1. Check that @p{FALSE} holds (assert_os: stop otherwise).
 *          2. Leave the switch.
 * 7. Call @p msection_leave() with the address of @p{blackboard->section}.
 *
 * @calls
 * - msection_enter()
 * - memcpy()
 * - arinc_process_queue_add_common()
 * - msection_wait()
 * - msection_wq_del()
 * - assertion_os_fail()
 * - msection_leave()
 */
void READ_BLACKBOARD (
       /*in */ BLACKBOARD_ID_TYPE       BLACKBOARD_ID,
       /*in */ SYSTEM_TIME_TYPE         TIME_OUT,
       /*out*/ MESSAGE_ADDR_TYPE        MESSAGE_ADDR,
       /*out*/ MESSAGE_SIZE_TYPE        *LENGTH,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{
   if ((BLACKBOARD_ID <= 0) || ((size_t)BLACKBOARD_ID > nblackboards_used)) {
      // Incorrect blackboard identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_blackboard_t* blackboard = &arinc_blackboards[BLACKBOARD_ID - 1];

   msection_enter(&blackboard->section);

   if(blackboard->message_size > 0) {
      // There is a message in the blackboard.
      (void) memcpy(MESSAGE_ADDR, blackboard->message,
                    blackboard->message_size);
      *LENGTH = blackboard->message_size;
      *RETURN_CODE = NO_ERROR;
   }
   else if(TIME_OUT == 0)
   {
      // There is no message in blackboard but waiting is not requested.
      *LENGTH = 0;
      *RETURN_CODE = NOT_AVAILABLE;
   }
   else {
      // Blackboard is empty and waiting is *requested* by the caller.
      // (whether waiting is *allowed* will be checked by the kernel.)
      pok_thread_id_t t = kshd.current_thread_id;

      kshd.tshd[t].wq_buffer.dst = MESSAGE_ADDR;

      /*
       * ARINC explicitely says, that:
       * 
       * If processes were waiting on the empty blackboard, the
       * processes will be released on a priority followed by FIFO (when
       * priorities are equal) basis.
       */
      arinc_process_queue_add_common(&blackboard->process_queue, PRIORITY);

      switch(msection_wait(&blackboard->section, TIME_OUT))
      {
      case EOK:
         // Message is already copied from the blackboard by the notifier.
         *LENGTH = kshd.tshd[t].wq_len;
         *RETURN_CODE = NO_ERROR;
         break;
      case EDEADLK: // Waiting is not allowed
      case ECANCELED:
         // Thread has been STOP()-ed or [IPPC] server thread has been
         // cancelled.
         msection_wq_del(&blackboard->process_queue, t);
         *LENGTH = 0;
         *RETURN_CODE = INVALID_MODE;
         break;
      case ETIMEDOUT:
         // Timeout
         msection_wq_del(&blackboard->process_queue, t);
         *LENGTH = 0;
         *RETURN_CODE = TIMED_OUT;
         break;
      default:
         assert_os(FALSE);
         break;
      }
   }

   msection_leave(&blackboard->section);
}

/**
 * @funcname CLEAR_BLACKBOARD
 *
 * @description
 * Clears the message of a blackboard (ARINC 653 service).
 *
 * @params
 * @table
 * @row{BLACKBOARD_ID, BLACKBOARD_ID_TYPE, [in] The blackboard.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_blackboards, arinc_blackboard_t *, The blackboards of the
 *   partition}
 * @row{nblackboards_used, size_t, The number of blackboards created}
 * @endtable
 *
 * @locals
 * @table
 * @row{blackboard, arinc_blackboard_t *, The blackboard}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p BLACKBOARD_ID is less than or equal to @p 0 or
 *    @p{(size_t)BLACKBOARD_ID} is greater than @p{nblackboards_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p blackboard to the address of
 *    @p{arinc_blackboards[BLACKBOARD_ID - 1]}.
 * 3. Call @p msection_enter() with the address of @p{blackboard->section}.
 * 4. Set @p{blackboard->message_size} to @p 0.
 * 5. Call @p msection_leave() with the address of @p{blackboard->section}.
 * 6. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
void CLEAR_BLACKBOARD (
       /*in */ BLACKBOARD_ID_TYPE       BLACKBOARD_ID,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{
   if ((BLACKBOARD_ID <= 0) || ((size_t)BLACKBOARD_ID > nblackboards_used)) {
      // Incorrect blackboard identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_blackboard_t* blackboard = &arinc_blackboards[BLACKBOARD_ID - 1];

   msection_enter(&blackboard->section);
   blackboard->message_size = 0;
   msection_leave(&blackboard->section);

   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname GET_BLACKBOARD_ID
 *
 * @description
 * Returns the ID of a blackboard by name (ARINC 653 service).
 *
 * @params
 * @table
 * @row{BLACKBOARD_NAME, const BLACKBOARD_NAME_TYPE, [in] The name.}
 * @row{BLACKBOARD_ID, BLACKBOARD_ID_TYPE *, [out] Where the ID is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_CONFIG.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_blackboards, arinc_blackboard_t *, The blackboards of the
 *   partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{blackboard, arinc_blackboard_t *, The blackboard}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p find_blackboard() with the argument @p BLACKBOARD_NAME, and store
 *    the result in @p blackboard.
 * 2. If @p blackboard is NULL:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *    2. Return.
 * 3. Set @p{*BLACKBOARD_ID} to @p{(blackboard - arinc_blackboards) + 1}.
 * 4. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - find_blackboard()
 */
void GET_BLACKBOARD_ID (
       /*in */ const BLACKBOARD_NAME_TYPE     BLACKBOARD_NAME,
       /*out*/ BLACKBOARD_ID_TYPE       *BLACKBOARD_ID,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{

   arinc_blackboard_t* blackboard = find_blackboard(BLACKBOARD_NAME);
   if(blackboard == NULL) {
      *RETURN_CODE = INVALID_CONFIG;
      return;
   }

   *BLACKBOARD_ID = (blackboard - arinc_blackboards) + 1;
   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname GET_BLACKBOARD_STATUS
 *
 * @description
 * Returns the status of a blackboard (ARINC 653 service): its maximum message
 * size, whether it is empty and the number of waiting processes.
 *
 * @params
 * @table
 * @row{BLACKBOARD_ID, BLACKBOARD_ID_TYPE, [in] The blackboard.}
 * @row{BLACKBOARD_STATUS, BLACKBOARD_STATUS_TYPE *, [out] Where the status is
 *   stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_blackboards, arinc_blackboard_t *, The blackboards of the
 *   partition}
 * @row{nblackboards_used, size_t, The number of blackboards created}
 * @endtable
 *
 * @locals
 * @table
 * @row{blackboard, arinc_blackboard_t *, The blackboard}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p BLACKBOARD_ID is less than or equal to @p 0 or
 *    @p{(size_t)BLACKBOARD_ID} is greater than @p{nblackboards_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p blackboard to the address of
 *    @p{arinc_blackboards[BLACKBOARD_ID - 1]}.
 * 3. Set @p{BLACKBOARD_STATUS->MAX_MESSAGE_SIZE} to
 *    @p{blackboard->max_message_size}.
 * 4. Call @p msection_enter() with the address of @p{blackboard->section}.
 * 5. If @p{blackboard->message_size} is equal to @p 0:
 *    1. Set @p{BLACKBOARD_STATUS->EMPTY_INDICATOR} to @p{EMPTY}.
 * 6. Otherwise:
 *    1. Set @p{BLACKBOARD_STATUS->EMPTY_INDICATOR} to @p{OCCUPIED}.
 * 7. Call @p msection_wq_size() with the arguments the address of
 *    @p{blackboard->section} and the address of @p{blackboard->process_queue},
 *    and store the result in @p{BLACKBOARD_STATUS->WAITING_PROCESSES}.
 * 8. Call @p msection_leave() with the address of @p{blackboard->section}.
 * 9. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - msection_enter()
 * - msection_wq_size()
 * - msection_leave()
 */
void GET_BLACKBOARD_STATUS (
       /*in */ BLACKBOARD_ID_TYPE       BLACKBOARD_ID,
       /*out*/ BLACKBOARD_STATUS_TYPE   *BLACKBOARD_STATUS,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{
   if ((BLACKBOARD_ID <= 0) || ((size_t)BLACKBOARD_ID > nblackboards_used)) {
      // Incorrect blackboard identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_blackboard_t* blackboard = &arinc_blackboards[BLACKBOARD_ID - 1];

   BLACKBOARD_STATUS->MAX_MESSAGE_SIZE = blackboard->max_message_size;

   msection_enter(&blackboard->section);
   if (blackboard->message_size == 0) {
      BLACKBOARD_STATUS->EMPTY_INDICATOR = EMPTY;
   } else {
      BLACKBOARD_STATUS->EMPTY_INDICATOR = OCCUPIED;
   }
   BLACKBOARD_STATUS->WAITING_PROCESSES =
      msection_wq_size(&blackboard->section, &blackboard->process_queue);
   msection_leave(&blackboard->section);

   *RETURN_CODE = NO_ERROR;
}
#endif
