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
 */

/**
 * @file
 * ARINC 653 buffers (intra-partition communication): CREATE_BUFFER,
 * SEND_BUFFER, RECEIVE_BUFFER, GET_BUFFER_ID and GET_BUFFER_STATUS. The
 * messages are kept in a ring.
 */

#include <config.h>

#ifdef POK_NEEDS_ARINC653_BUFFER

#include "buffer.h"

#include <arinc653/types.h>
#include <arinc653/buffer.h>
#include <types.h>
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
 * and the start of its array; a message is found at the start of the message
 * array plus its index times the message stride.
 */

static size_t nbuffers_used = 0;

/**
 * @funcname find_buffer
 *
 * @description
 * Finds a buffer by name (case insensitive).
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name.}
 * @endtable
 *
 * @return The buffer, or NULL if there is none.
 *
 * @globals
 * @table
 * @row{arinc_buffers, arinc_buffer_t *, The buffers of the partition}
 * @row{nbuffers_used, size_t, The number of buffers created}
 * @endtable
 *
 * @locals
 * @table
 * @row{buffer, arinc_buffer_t *, The buffer}
 * @row{i, size_t, The index of a buffer}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p nbuffers_used, repeat
 *    (after each pass: increment @p i):
 *    1. Set @p buffer to the address of @p{arinc_buffers[i]}.
 *    2. If @p{strncasecmp(buffer->buffer_name, name, MAX_NAME_LENGTH)} is equal
 *       to @p 0:
 *       1. Return @p buffer.
 * 2. Return @p NULL.
 *
 * @calls
 * - strncasecmp()
 */
static arinc_buffer_t* find_buffer(const char* name)
{
   for(size_t i = 0U; i < nbuffers_used; i++)
   {
      arinc_buffer_t* buffer = &arinc_buffers[i];
      if(strncasecmp(buffer->buffer_name, name, MAX_NAME_LENGTH) == 0) {
         return buffer;
      }
   }

   return NULL;
}

/**
 * @funcname message_index
 *
 * @description
 * Returns the index in the ring of the message at an offset from the first one.
 *
 * @params
 * @table
 * @row{buffer, arinc_buffer_t *, [in] The buffer.}
 * @row{offset, MESSAGE_RANGE_TYPE, [in] The offset.}
 * @endtable
 *
 * @return The index.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{res, MESSAGE_RANGE_TYPE, The index}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p res to @p{buffer->base_offset + offset}.
 * 2. If @p res is greater than or equal to @p{buffer->max_nb_message}:
 *    1. Subtract @p{buffer->max_nb_message} from @p res.
 * 3. Return @p res.
 *
 * @calls
 * None.
 */
static MESSAGE_RANGE_TYPE
message_index(arinc_buffer_t* buffer, MESSAGE_RANGE_TYPE offset)
{
   MESSAGE_RANGE_TYPE res = buffer->base_offset + offset;

   if(res >= buffer->max_nb_message) {
      res -= buffer->max_nb_message;
   }

   return res;
}

/**
 * @funcname message_at
 *
 * @description
 * Returns the message at an index of the ring.
 *
 * @params
 * @table
 * @row{buffer, arinc_buffer_t *, [in] The buffer.}
 * @row{index, MESSAGE_RANGE_TYPE, [in] The index.}
 * @endtable
 *
 * @return The message.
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
 * 1. Return @p{buffer->messages + (buffer->message_stride * index)}.
 *
 * @calls
 * None.
 */
static char*
message_at(arinc_buffer_t* buffer, MESSAGE_RANGE_TYPE index)
{
   return buffer->messages + (buffer->message_stride * index);
}

/**
 * @funcname CREATE_BUFFER
 *
 * @description
 * Creates a buffer (ARINC 653 service), not in NORMAL mode: its messages and
 * their sizes come from the message allocator.
 *
 * @params
 * @table
 * @row{BUFFER_NAME, const BUFFER_NAME_TYPE, [in] The name.}
 * @row{MAX_MESSAGE_SIZE, MESSAGE_SIZE_TYPE, [in] The maximum size of a
 *   message.}
 * @row{MAX_NB_MESSAGE, MESSAGE_RANGE_TYPE, [in] The maximum number of
 *   messages.}
 * @row{QUEUING_DISCIPLINE, QUEUING_DISCIPLINE_TYPE, [in] The discipline of the
 *   waiting processes (FIFO or PRIORITY).}
 * @row{BUFFER_ID, BUFFER_ID_TYPE *, [out] Where its ID is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_MODE, NO_ACTION (the name exists), INVALID_CONFIG (too
 *   many or no memory) or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_buffers, arinc_buffer_t *, The buffers of the partition}
 * @row{arinc_config_nbuffers, size_t, The maximum number of buffers
 *   (configuration)}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @row{nbuffers_used, size_t, The number of buffers created}
 * @endtable
 *
 * @locals
 * @table
 * @row{astate, arinc_allocator_state, The allocator's state before}
 * @row{buffer, arinc_buffer_t *, The new buffer}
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
 * 2. If @p{find_buffer(BUFFER_NAME)} is not NULL:
 *    1. Set @p{*RETURN_CODE} to @p{NO_ACTION}.
 *    2. Return.
 * 3. If @p nbuffers_used is equal to @p{arinc_config_nbuffers}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *    2. Return.
 * 4. If @p MAX_MESSAGE_SIZE is less than or equal to @p 0 or
 *    @p MAX_MESSAGE_SIZE is greater than @p{SYSTEM_LIMIT_MESSAGE_SIZE}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 5. If @p MAX_NB_MESSAGE is less than or equal to @p 0 or @p MAX_NB_MESSAGE is
 *    greater than @p{SYSTEM_LIMIT_NUMBER_OF_MESSAGES}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 6. If @p QUEUING_DISCIPLINE is not equal to @p{FIFO} and
 *    @p QUEUING_DISCIPLINE is not equal to @p{PRIORITY}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 7. Set @p buffer to the address of @p{arinc_buffers[nbuffers_used]}.
 * 8. Set @p{buffer->max_message_size} to @p MAX_MESSAGE_SIZE.
 * 9. Call @p ALIGN() with the arguments @p{buffer->max_message_size} and
 *    @p{__alignof__(int32_t)}, and store the result in
 *    @p{buffer->message_stride}.
 * 10. Set @p{buffer->max_nb_message} to @p MAX_NB_MESSAGE.
 * 11. Call @p arinc_allocator_get_state(), and store the result in @p astate.
 * 12. Call @p arinc_alloc() with the arguments
 *     @p{buffer->message_stride * buffer->max_nb_message} and
 *     @p{__alignof__(int32_t)}, and store the result in @p{buffer->messages}.
 * 13. Call @p arinc_alloc() with the arguments
 *     @p{(size_t)buffer->max_nb_message * sizeof(*buffer->messages_size)} and
 *     @p{__alignof__(*buffer->messages_size)}, and store the result in
 *     @p{buffer->messages_size}.
 * 14. If @p{buffer->messages} is NULL or @p{buffer->messages_size} is NULL:
 *     1. Call @p arinc_allocator_reset_state() with the argument @p astate.
 *     2. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *     3. Return.
 * 15. Call @p strncpy() with the arguments @p{buffer->buffer_name},
 *     @p BUFFER_NAME and @p{MAX_NAME_LENGTH}.
 * 16. Call @p msection_init() with the address of @p{buffer->section}.
 * 17. Call @p msection_wq_init() with the address of @p{buffer->process_queue}.
 * 18. Set @p{buffer->base_offset} to @p 0.
 * 19. Set @p{buffer->discipline} to @p QUEUING_DISCIPLINE.
 * 20. Set @p{*BUFFER_ID} to @p{nbuffers_used + 1U}.
 * 21. Increment @p nbuffers_used.
 * 22. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - find_buffer()
 * - ALIGN()
 * - arinc_allocator_get_state()
 * - arinc_alloc()
 * - arinc_allocator_reset_state()
 * - strncpy()
 * - msection_init()
 * - msection_wq_init()
 */
void CREATE_BUFFER (
       /*in */ const BUFFER_NAME_TYPE         BUFFER_NAME,
       /*in */ MESSAGE_SIZE_TYPE        MAX_MESSAGE_SIZE,
       /*in */ MESSAGE_RANGE_TYPE       MAX_NB_MESSAGE,
       /*in */ QUEUING_DISCIPLINE_TYPE  QUEUING_DISCIPLINE,
       /*out*/ BUFFER_ID_TYPE           *BUFFER_ID,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{
   if(kshd.partition_mode == POK_PARTITION_MODE_NORMAL) {
      // Cannot create buffer in NORMAL mode
      *RETURN_CODE = INVALID_MODE;
      return;
   }


   if(find_buffer(BUFFER_NAME) != NULL) {
      // Buffer with given name already exists.
      *RETURN_CODE = NO_ACTION;
      return;
   }

   if(nbuffers_used == arinc_config_nbuffers) {
      // Too many buffers
      *RETURN_CODE = INVALID_CONFIG;
      return;
   }

   if((MAX_MESSAGE_SIZE <= 0)
      || (MAX_MESSAGE_SIZE > SYSTEM_LIMIT_MESSAGE_SIZE)) {
      // Message size is non-positive or too high.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   if((MAX_NB_MESSAGE <= 0)
      || (MAX_NB_MESSAGE > SYSTEM_LIMIT_NUMBER_OF_MESSAGES)) {
      // Number of messages is non-positive or too high.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   if((QUEUING_DISCIPLINE != FIFO) && (QUEUING_DISCIPLINE != PRIORITY)) {
      // Incorrect discipline value.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }


   arinc_buffer_t* buffer = &arinc_buffers[nbuffers_used];

   buffer->max_message_size = MAX_MESSAGE_SIZE;
   // Optimize messages for copiing.
   buffer->message_stride = ALIGN(buffer->max_message_size, __alignof__(int32_t));
   buffer->max_nb_message = MAX_NB_MESSAGE;

   arinc_allocator_state astate = arinc_allocator_get_state();

   buffer->messages = arinc_alloc(buffer->message_stride * buffer->max_nb_message, __alignof__(int32_t));
   buffer->messages_size = arinc_alloc(
       (size_t)buffer->max_nb_message * sizeof(*buffer->messages_size),
      __alignof__(*buffer->messages_size));

   if((buffer->messages == NULL) || (buffer->messages_size == NULL))
   {
      // Failed to allocate message queue.
      arinc_allocator_reset_state(astate);
      *RETURN_CODE = INVALID_CONFIG;
      return;
   }

   // The name may be shorter than MAX_NAME_LENGTH: don't read past its end.
   (void) strncpy(buffer->buffer_name, BUFFER_NAME, MAX_NAME_LENGTH);
   msection_init(&buffer->section);
   msection_wq_init(&buffer->process_queue);
   buffer->base_offset = 0;
   buffer->discipline = QUEUING_DISCIPLINE;

   *BUFFER_ID = nbuffers_used + 1U;// Avoid 0 value.

   nbuffers_used++;

   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname SEND_BUFFER
 *
 * @description
 * Sends a message to a buffer (ARINC 653 service): to the first waiting
 * receiver, or into the ring; if the buffer is full, the process waits up to a
 * time-out.
 *
 * @params
 * @table
 * @row{BUFFER_ID, BUFFER_ID_TYPE, [in] The buffer.}
 * @row{MESSAGE_ADDR, const APEX_BYTE *, [in] The message.}
 * @row{LENGTH, MESSAGE_SIZE_TYPE, [in] Its length.}
 * @row{TIME_OUT, SYSTEM_TIME_TYPE, [in] The time-out (0: no wait).}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_PARAM, NOT_AVAILABLE, INVALID_MODE (waiting isn't
 *   allowed) or TIMED_OUT.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_buffers, arinc_buffer_t *, The buffers of the partition}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @row{nbuffers_used, size_t, The number of buffers created}
 * @endtable
 *
 * @locals
 * @table
 * @row{buffer, arinc_buffer_t *, The buffer}
 * @row{dst, char *, Its buffer}
 * @row{index, MESSAGE_RANGE_TYPE, The index of the new message}
 * @row{message_dest, char *, The new message}
 * @row{t, pok_thread_id_t, The current process}
 * @row{t_awoken, pok_thread_id_t, The receiver released}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p BUFFER_ID is less than or equal to @p 0 or @p{(size_t)BUFFER_ID} is
 *    greater than @p{nbuffers_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p buffer to the address of @p{arinc_buffers[BUFFER_ID - 1]}.
 * 3. If @p LENGTH is less than or equal to @p 0 or @p LENGTH is greater than
 *    @p{buffer->max_message_size}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 4. Call @p msection_enter() with the address of @p{buffer->section}.
 * 5. If @p{buffer->nb_message} is less than @p{buffer->max_nb_message}:
 *    1. If
 *       @p{msection_wq_notify(&buffer->section, &buffer->process_queue, FALSE)}
 *       is equal to @p{EOK}:
 *       1. Set @p t_awoken to @p{buffer->process_queue.first}.
 *       2. Set @p dst to @p{kshd.tshd[t_awoken].wq_buffer.dst}.
 *       3. Call @p memcpy() with the arguments @p dst, @p MESSAGE_ADDR and
 *          @p LENGTH.
 *       4. Set @p{kshd.tshd[t_awoken].wq_len} to @p LENGTH.
 *       5. Call @p msection_wq_del() with the arguments the address of
 *          @p{buffer->process_queue} and @p t_awoken.
 *    2. Otherwise:
 *       1. Call @p message_index() with the arguments @p buffer and
 *          @p{buffer->nb_message}, and store the result in @p index.
 *       2. Call @p message_at() with the arguments @p buffer and @p index, and
 *          store the result in @p message_dest.
 *       3. Call @p memcpy() with the arguments @p message_dest, @p MESSAGE_ADDR
 *          and @p LENGTH.
 *       4. Set @p{buffer->messages_size[index]} to @p LENGTH.
 *       5. Increment @p{buffer->nb_message}.
 *    3. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 * 6. Otherwise, if @p TIME_OUT is equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{NOT_AVAILABLE}.
 * 7. Otherwise:
 *    1. Set @p t to @p kshd.current_thread_id.
 *    2. Set @p{kshd.tshd[t].wq_buffer.src} to @p MESSAGE_ADDR.
 *    3. Set @p{kshd.tshd[t].wq_len} to @p LENGTH.
 *    4. Call @p arinc_process_queue_add_common() with the arguments the address
 *       of @p{buffer->process_queue} and @p{buffer->discipline}.
 *    5. Depending on @p{msection_wait(&buffer->section, TIME_OUT)}:
 *       1. Case @p{EOK}:
 *          1. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *          2. Leave the switch.
 *       2. Case @p{EDEADLK} or @p{ECANCELED}:
 *          1. Call @p msection_wq_del() with the arguments the address of
 *             @p{buffer->process_queue} and @p t.
 *          2. Set @p{*RETURN_CODE} to @p{INVALID_MODE}.
 *          3. Leave the switch.
 *       3. Case @p{ETIMEDOUT}:
 *          1. Call @p msection_wq_del() with the arguments the address of
 *             @p{buffer->process_queue} and @p t.
 *          2. Set @p{*RETURN_CODE} to @p{TIMED_OUT}.
 *          3. Leave the switch.
 *       4. Otherwise (default):
 *          1. Check that @p{FALSE} holds (assert_os: stop otherwise).
 *          2. Leave the switch.
 * 8. Call @p msection_leave() with the address of @p{buffer->section}.
 *
 * @calls
 * - msection_enter()
 * - msection_wq_notify()
 * - memcpy()
 * - msection_wq_del()
 * - message_index()
 * - message_at()
 * - arinc_process_queue_add_common()
 * - msection_wait()
 * - assertion_os_fail()
 * - msection_leave()
 */
void SEND_BUFFER (
       /*in */ BUFFER_ID_TYPE           BUFFER_ID,
       /*in */ const APEX_BYTE *       MESSAGE_ADDR,       /* by reference */
       /*in */ MESSAGE_SIZE_TYPE        LENGTH,
       /*in */ SYSTEM_TIME_TYPE         TIME_OUT,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{
   if ((BUFFER_ID <= 0) || ((size_t)BUFFER_ID > nbuffers_used)) {
      // Incorrect buffer identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_buffer_t* buffer = &arinc_buffers[BUFFER_ID - 1];

   if((LENGTH <= 0) || (LENGTH > buffer->max_message_size)) {
      // LENGTH is non-positive or too big.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   msection_enter(&buffer->section);

   if(buffer->nb_message < buffer->max_nb_message)
   {
      // Buffer is not full.
      if(msection_wq_notify(&buffer->section,
         &buffer->process_queue, FALSE) == EOK) {
         // There are waiters on buffer. We have already awoken the first of them.
         pok_thread_id_t t_awoken = buffer->process_queue.first;

         char* dst = kshd.tshd[t_awoken].wq_buffer.dst;

         (void) memcpy(dst, MESSAGE_ADDR, LENGTH);
         kshd.tshd[t_awoken].wq_len = LENGTH;

         msection_wq_del(&buffer->process_queue, t_awoken);
      }
      else {
         // No processes are waiting on buffer.
         MESSAGE_RANGE_TYPE index = message_index(buffer,
            buffer->nb_message);

         char* message_dest = message_at(buffer, index);

         (void) memcpy(message_dest, MESSAGE_ADDR, LENGTH);
         buffer->messages_size[index] = LENGTH;

         buffer->nb_message++;
      }

      *RETURN_CODE = NO_ERROR;
   }
   else if(TIME_OUT == 0) {
      // Buffer is full but waiting is not requested.
      *RETURN_CODE = NOT_AVAILABLE;
   }
   else {
      // Buffer is full and waiting is *requested* by the caller.
      // (whether waiting is *allowed* will be checked by the kernel.)
      pok_thread_id_t t = kshd.current_thread_id;

      kshd.tshd[t].wq_buffer.src = MESSAGE_ADDR;
      kshd.tshd[t].wq_len = LENGTH;

      arinc_process_queue_add_common(&buffer->process_queue, buffer->discipline);

      switch(msection_wait(&buffer->section, TIME_OUT))
      {
      case EOK:
         // Message is already copied into the buffer by the notifier.
         *RETURN_CODE = NO_ERROR;
         break;
      case EDEADLK: // Waiting is not allowed
      case ECANCELED:
         // Thread has been STOP()-ed or [IPPC] server thread has been
         // cancelled.
         msection_wq_del(&buffer->process_queue, t);
         *RETURN_CODE = INVALID_MODE;
         break;
      case ETIMEDOUT:
         // Timeout
         msection_wq_del(&buffer->process_queue, t);
         *RETURN_CODE = TIMED_OUT;
         break;
      default:
         assert_os(FALSE);
         break;
      }
   }

   msection_leave(&buffer->section);
}

/**
 * @funcname RECEIVE_BUFFER
 *
 * @description
 * Receives the first message of a buffer (ARINC 653 service); the first waiting
 * sender's message then goes into the ring. If the buffer is empty, the process
 * waits up to a time-out.
 *
 * @params
 * @table
 * @row{BUFFER_ID, BUFFER_ID_TYPE, [in] The buffer.}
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
 * @row{arinc_buffers, arinc_buffer_t *, The buffers of the partition}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @row{nbuffers_used, size_t, The number of buffers created}
 * @endtable
 *
 * @locals
 * @table
 * @row{buffer, arinc_buffer_t *, The buffer}
 * @row{index, MESSAGE_RANGE_TYPE, The index of the first message}
 * @row{len, MESSAGE_SIZE_TYPE, Its length}
 * @row{src, const char *, The first message}
 * @row{t, pok_thread_id_t, The current process}
 * @row{t_awoken, pok_thread_id_t, The sender released}
 * @row{w_dest, char *, Its place in the ring}
 * @row{w_index, MESSAGE_RANGE_TYPE, The index of its message}
 * @row{w_len, MESSAGE_SIZE_TYPE, Its length}
 * @row{w_src, const char *, Its message}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p BUFFER_ID is less than or equal to @p 0 or @p{(size_t)BUFFER_ID} is
 *    greater than @p{nbuffers_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p buffer to the address of @p{arinc_buffers[BUFFER_ID - 1]}.
 * 3. Call @p msection_enter() with the address of @p{buffer->section}.
 * 4. If @p{buffer->nb_message} is greater than @p 0:
 *    1. Call @p message_index() with the arguments @p buffer and @p 0, and
 *       store the result in @p index.
 *    2. Call @p message_at() with the arguments @p buffer and @p index, and
 *       store the result in @p src.
 *    3. Set @p len to @p{buffer->messages_size[index]}.
 *    4. Call @p memcpy() with the arguments @p MESSAGE_ADDR, @p src and @p len.
 *    5. Call @p message_index() with the arguments @p buffer and @p 1, and
 *       store the result in @p{buffer->base_offset}.
 *    6. Decrement @p{buffer->nb_message}.
 *    7. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *    8. Set @p{*LENGTH} to @p len.
 *    9. If
 *       @p{msection_wq_notify(&buffer->section, &buffer->process_queue, FALSE)}
 *       is equal to @p{EOK}:
 *       1. Set @p t_awoken to @p{buffer->process_queue.first}.
 *       2. Call @p message_index() with the arguments @p buffer and
 *          @p{buffer->nb_message}, and store the result in @p w_index.
 *       3. Call @p message_at() with the arguments @p buffer and @p w_index,
 *          and store the result in @p w_dest.
 *       4. Set @p w_src to @p{kshd.tshd[t_awoken].wq_buffer.src}.
 *       5. Set @p w_len to @p{kshd.tshd[t_awoken].wq_len}.
 *       6. Call @p memcpy() with the arguments @p w_dest, @p w_src and
 *          @p w_len.
 *       7. Set @p{buffer->messages_size[w_index]} to @p w_len.
 *       8. Increment @p{buffer->nb_message}.
 *       9. Call @p msection_wq_del() with the arguments the address of
 *          @p{buffer->process_queue} and @p t_awoken.
 * 5. Otherwise, if @p TIME_OUT is equal to @p 0:
 *    1. Set @p{*LENGTH} to @p 0.
 *    2. Set @p{*RETURN_CODE} to @p{NOT_AVAILABLE}.
 * 6. Otherwise:
 *    1. Set @p t to @p kshd.current_thread_id.
 *    2. Set @p{kshd.tshd[t].wq_buffer.dst} to @p MESSAGE_ADDR.
 *    3. Call @p arinc_process_queue_add_common() with the arguments the address
 *       of @p{buffer->process_queue} and @p{buffer->discipline}.
 *    4. Depending on @p{msection_wait(&buffer->section, TIME_OUT)}:
 *       1. Case @p{EOK}:
 *          1. Set @p{*LENGTH} to @p{kshd.tshd[t].wq_len}.
 *          2. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *          3. Leave the switch.
 *       2. Case @p{EDEADLK} or @p{ECANCELED}:
 *          1. Call @p msection_wq_del() with the arguments the address of
 *             @p{buffer->process_queue} and @p t.
 *          2. Set @p{*LENGTH} to @p 0.
 *          3. Set @p{*RETURN_CODE} to @p{INVALID_MODE}.
 *          4. Leave the switch.
 *       3. Case @p{ETIMEDOUT}:
 *          1. Call @p msection_wq_del() with the arguments the address of
 *             @p{buffer->process_queue} and @p t.
 *          2. Set @p{*LENGTH} to @p 0.
 *          3. Set @p{*RETURN_CODE} to @p{TIMED_OUT}.
 *          4. Leave the switch.
 *       4. Otherwise (default):
 *          1. Check that @p{FALSE} holds (assert_os: stop otherwise).
 *          2. Leave the switch.
 * 7. Call @p msection_leave() with the address of @p{buffer->section}.
 *
 * @calls
 * - msection_enter()
 * - message_index()
 * - message_at()
 * - memcpy()
 * - msection_wq_notify()
 * - msection_wq_del()
 * - arinc_process_queue_add_common()
 * - msection_wait()
 * - assertion_os_fail()
 * - msection_leave()
 */
void RECEIVE_BUFFER (
       /*in */ BUFFER_ID_TYPE           BUFFER_ID,
       /*in */ SYSTEM_TIME_TYPE         TIME_OUT,
       /*out*/ MESSAGE_ADDR_TYPE        MESSAGE_ADDR,
       /*out*/ MESSAGE_SIZE_TYPE        *LENGTH,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{
   if ((BUFFER_ID <= 0) || ((size_t)BUFFER_ID > nbuffers_used)) {
      // Incorrect buffer identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_buffer_t* buffer = &arinc_buffers[BUFFER_ID - 1];

   msection_enter(&buffer->section);

   if(buffer->nb_message > 0)
   {
      // Buffer is not empty.
      MESSAGE_RANGE_TYPE index = message_index(buffer, 0);
      const char* src = message_at(buffer, index);
      MESSAGE_SIZE_TYPE len = buffer->messages_size[index];

      (void) memcpy(MESSAGE_ADDR, src, len);

      buffer->base_offset = message_index(buffer, 1);
      buffer->nb_message--;

      *RETURN_CODE = NO_ERROR;
      *LENGTH = len;

      if(msection_wq_notify(&buffer->section,
         &buffer->process_queue, FALSE) == EOK) {
         // There are waiters on buffer. We have already awoken the first of them.
         pok_thread_id_t t_awoken = buffer->process_queue.first;

         MESSAGE_RANGE_TYPE w_index = message_index(buffer, buffer->nb_message);
         char* w_dest = message_at(buffer, w_index);

         const char* w_src = kshd.tshd[t_awoken].wq_buffer.src;
         MESSAGE_SIZE_TYPE w_len = kshd.tshd[t_awoken].wq_len;

         (void) memcpy(w_dest, w_src, w_len);
         buffer->messages_size[w_index] = w_len;

         buffer->nb_message++;

         msection_wq_del(&buffer->process_queue, t_awoken);
      }
   }
   else if(TIME_OUT == 0) {
      // Buffer is empty but waiting is not requested.
      *LENGTH = 0;
      *RETURN_CODE = NOT_AVAILABLE;
   }
   else {
      // Buffer is empty and waiting is *requested* by the caller.
      // (whether waiting is *allowed* will be checked by the kernel.)
      pok_thread_id_t t = kshd.current_thread_id;

      kshd.tshd[t].wq_buffer.dst = MESSAGE_ADDR;

      arinc_process_queue_add_common(&buffer->process_queue, buffer->discipline);

      switch(msection_wait(&buffer->section, TIME_OUT))
      {
      case EOK:
         // Message is already copied from the buffer by the notifier.
         *LENGTH = kshd.tshd[t].wq_len;
         *RETURN_CODE = NO_ERROR;
         break;
      case EDEADLK: // Waiting is not allowed
      case ECANCELED:
         // Thread has been STOP()-ed or [IPPC] server thread has been
         // cancelled.
         msection_wq_del(&buffer->process_queue, t);
         *LENGTH = 0;
         *RETURN_CODE = INVALID_MODE;
         break;
      case ETIMEDOUT:
         // Timeout
         msection_wq_del(&buffer->process_queue, t);
         *LENGTH = 0;
         *RETURN_CODE = TIMED_OUT;
         break;
      default:
         assert_os(FALSE);
         break;
      }
   }

   msection_leave(&buffer->section);
}

/**
 * @funcname GET_BUFFER_ID
 *
 * @description
 * Returns the ID of a buffer by name (ARINC 653 service).
 *
 * @params
 * @table
 * @row{BUFFER_NAME, const BUFFER_NAME_TYPE, [in] The name.}
 * @row{BUFFER_ID, BUFFER_ID_TYPE *, [out] Where the ID is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_CONFIG.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_buffers, arinc_buffer_t *, The buffers of the partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{buffer, arinc_buffer_t *, The buffer}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p find_buffer() with the argument @p BUFFER_NAME, and store the
 *    result in @p buffer.
 * 2. If @p buffer is NULL:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *    2. Return.
 * 3. Set @p{*BUFFER_ID} to @p{(buffer - arinc_buffers) + 1}.
 * 4. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - find_buffer()
 */
void GET_BUFFER_ID (
       /*in */ const BUFFER_NAME_TYPE         BUFFER_NAME,
       /*out*/ BUFFER_ID_TYPE           *BUFFER_ID,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{

   arinc_buffer_t* buffer = find_buffer(BUFFER_NAME);
   if(buffer == NULL) {
      *RETURN_CODE = INVALID_CONFIG;
      return;
   }

   *BUFFER_ID = (buffer - arinc_buffers) + 1;
   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname GET_BUFFER_STATUS
 *
 * @description
 * Returns the status of a buffer (ARINC 653 service): the number of messages,
 * the maximum number and size, and the number of waiting processes.
 *
 * @params
 * @table
 * @row{BUFFER_ID, BUFFER_ID_TYPE, [in] The buffer.}
 * @row{BUFFER_STATUS, BUFFER_STATUS_TYPE *, [out] Where the status is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_buffers, arinc_buffer_t *, The buffers of the partition}
 * @row{nbuffers_used, size_t, The number of buffers created}
 * @endtable
 *
 * @locals
 * @table
 * @row{buffer, arinc_buffer_t *, The buffer}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p BUFFER_ID is less than or equal to @p 0 or @p{(size_t)BUFFER_ID} is
 *    greater than @p{nbuffers_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p buffer to the address of @p{arinc_buffers[BUFFER_ID - 1]}.
 * 3. Call @p msection_enter() with the address of @p{buffer->section}.
 * 4. Set @p{BUFFER_STATUS->NB_MESSAGE} to @p{buffer->nb_message}.
 * 5. Set @p{BUFFER_STATUS->MAX_NB_MESSAGE} to @p{buffer->max_nb_message}.
 * 6. Set @p{BUFFER_STATUS->MAX_MESSAGE_SIZE} to @p{buffer->max_message_size}.
 * 7. Call @p msection_wq_size() with the arguments the address of
 *    @p{buffer->section} and the address of @p{buffer->process_queue}, and
 *    store the result in @p{BUFFER_STATUS->WAITING_PROCESSES}.
 * 8. Call @p msection_leave() with the address of @p{buffer->section}.
 * 9. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - msection_enter()
 * - msection_wq_size()
 * - msection_leave()
 */
void GET_BUFFER_STATUS (
       /*in */ BUFFER_ID_TYPE           BUFFER_ID,
       /*out*/ BUFFER_STATUS_TYPE       *BUFFER_STATUS,
       /*out*/ RETURN_CODE_TYPE         *RETURN_CODE )
{
   if ((BUFFER_ID <= 0) || ((size_t)BUFFER_ID > nbuffers_used)) {
      // Incorrect buffer identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_buffer_t* buffer = &arinc_buffers[BUFFER_ID - 1];

   msection_enter(&buffer->section);

   BUFFER_STATUS->NB_MESSAGE = buffer->nb_message;
   BUFFER_STATUS->MAX_NB_MESSAGE = buffer->max_nb_message;
   BUFFER_STATUS->MAX_MESSAGE_SIZE = buffer->max_message_size;
   BUFFER_STATUS->WAITING_PROCESSES = msection_wq_size(&buffer->section,
      &buffer->process_queue);

   msection_leave(&buffer->section);

   *RETURN_CODE = NO_ERROR;
}

#endif
