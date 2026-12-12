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
 * guideline can't be followed.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: name
 * parameters are const (they are only read), so callers can pass string
 * literals.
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
 * ARINC 653 events (intra-partition communication): CREATE_EVENT,
 * SET_EVENT, RESET_EVENT, WAIT_EVENT, GET_EVENT_ID and GET_EVENT_STATUS.
 */

#include <config.h>

#ifdef POK_NEEDS_ARINC653_EVENT

#include "event.h"

#include <arinc653/types.h>
#include <arinc653/event.h>
#include <types.h>
#include <utils.h>

#include <kernel_shared_data.h>
#include <core/assert_os.h>

#include <string.h>
#include <strings.h>
#include <arinc_config.h>
#include "arinc_process_queue.h"

/*
 * MISRA C:2025 Rule 18.4 deviation (this file): thread and object IDs are
 * the index of an element, computed as the difference between its address
 * and the start of its array.
 */

static size_t nevents_used = 0;

/**
 * @funcname find_event
 *
 * @description
 * Finds an event by name (case insensitive).
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name.}
 * @endtable
 *
 * @return The event, or NULL if there is none.
 *
 * @globals
 * @table
 * @row{arinc_events, arinc_event_t *, The events of the partition}
 * @row{nevents_used, size_t, The number of events created}
 * @endtable
 *
 * @locals
 * @table
 * @row{event, arinc_event_t *, The event}
 * @row{i, size_t, The index of an event}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Set @p i to @p{0U}; then while @p i is less than @p nevents_used, repeat
 *    (after each pass: increment @p i):
 *    1. Set @p event to the address of @p{arinc_events[i]}.
 *    2. If @p{strncasecmp(event->event_name, name, MAX_NAME_LENGTH)} is equal
 *       to @p 0:
 *       1. Return @p event.
 * 2. Return @p NULL.
 *
 * @calls
 * - strncasecmp()
 */
static arinc_event_t* find_event(const char* name)
{
   for(size_t i = 0U; i < nevents_used; i++)
   {
      arinc_event_t* event = &arinc_events[i];
      if(strncasecmp(event->event_name, name, MAX_NAME_LENGTH) == 0) {
         return event;
      }
   }

   return NULL;
}


/**
 * @funcname CREATE_EVENT
 *
 * @description
 * Creates an event, down (ARINC 653 service), not in NORMAL mode.
 *
 * @params
 * @table
 * @row{EVENT_NAME, const EVENT_NAME_TYPE, [in] The name.}
 * @row{EVENT_ID, EVENT_ID_TYPE *, [out] Where its ID is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_MODE, NO_ACTION (the name exists) or INVALID_CONFIG (too
 *   many).}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_config_nevents, size_t, The maximum number of events
 *   (configuration)}
 * @row{arinc_events, arinc_event_t *, The events of the partition}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @row{nevents_used, size_t, The number of events created}
 * @endtable
 *
 * @locals
 * @table
 * @row{event, arinc_event_t *, The new event}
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
 * 2. If @p{find_event(EVENT_NAME)} is not NULL:
 *    1. Set @p{*RETURN_CODE} to @p{NO_ACTION}.
 *    2. Return.
 * 3. If @p nevents_used is equal to @p{arinc_config_nevents}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *    2. Return.
 * 4. Set @p event to the address of @p{arinc_events[nevents_used]}.
 * 5. Call @p strncpy() with the arguments @p{event->event_name}, @p EVENT_NAME
 *    and @p{MAX_NAME_LENGTH}.
 * 6. Call @p msection_init() with the address of @p{event->section}.
 * 7. Call @p msection_wq_init() with the address of @p{event->process_queue}.
 * 8. Set @p{event->event_state} to @p{DOWN}.
 * 9. Set @p{*EVENT_ID} to @p{nevents_used + 1U}.
 * 10. Increment @p nevents_used.
 * 11. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - find_event()
 * - strncpy()
 * - msection_init()
 * - msection_wq_init()
 */
void CREATE_EVENT (const EVENT_NAME_TYPE EVENT_NAME,
                   EVENT_ID_TYPE *EVENT_ID,
                   RETURN_CODE_TYPE *RETURN_CODE)
{
   if(kshd.partition_mode == POK_PARTITION_MODE_NORMAL) {
      // Cannot create buffer in NORMAL mode
      *RETURN_CODE = INVALID_MODE;
      return;
   }

   if(find_event(EVENT_NAME) != NULL) {
      // Event with given name already exists.
      *RETURN_CODE = NO_ACTION;
      return;
   }

   if(nevents_used == arinc_config_nevents) {
      // Too many events
      *RETURN_CODE = INVALID_CONFIG;
      return;
   }

   arinc_event_t* event = &arinc_events[nevents_used];

   // The name may be shorter than MAX_NAME_LENGTH: don't read past its end.
   (void) strncpy(event->event_name, EVENT_NAME, MAX_NAME_LENGTH);
   msection_init(&event->section);
   msection_wq_init(&event->process_queue);
   event->event_state = DOWN;

   *EVENT_ID = nevents_used + 1U;// Avoid 0 value.

   nevents_used++;

   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname SET_EVENT
 *
 * @description
 * Sets an event up (ARINC 653 service): every process waiting on it is
 * released.
 *
 * @params
 * @table
 * @row{EVENT_ID, EVENT_ID_TYPE, [in] The event.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_events, arinc_event_t *, The events of the partition}
 * @row{nevents_used, size_t, The number of events created}
 * @endtable
 *
 * @locals
 * @table
 * @row{event, arinc_event_t *, The event}
 * @row{t, pok_thread_id_t, A waiting process}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p EVENT_ID is less than or equal to @p 0 or @p{(size_t)EVENT_ID} is
 *    greater than @p{nevents_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p event to the address of @p{arinc_events[EVENT_ID - 1]}.
 * 3. Call @p msection_enter() with the address of @p{event->section}.
 * 4. Set @p{event->event_state} to @p{UP}.
 * 5. If @p{msection_wq_notify(&event->section, &event->process_queue, TRUE)} is
 *    equal to @p{EOK}:
 *    1. Set @p t to @p{event->process_queue.first}.
 *    2. Repeat the following while @p t is not equal to @p{JET_THREAD_ID_NONE}
 *       (at least once):
 *       1. Call @p msection_wq_del() with the arguments the address of
 *          @p{event->process_queue} and @p t.
 *       2. Set @p t to @p{event->process_queue.first}.
 * 6. Call @p msection_leave() with the address of @p{event->section}.
 * 7. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - msection_enter()
 * - msection_wq_notify()
 * - msection_wq_del()
 * - msection_leave()
 */
void SET_EVENT (EVENT_ID_TYPE EVENT_ID,
                RETURN_CODE_TYPE *RETURN_CODE)
{
   if ((EVENT_ID <= 0) || ((size_t)EVENT_ID > nevents_used)) {
      // Incorrect event identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_event_t* event = &arinc_events[EVENT_ID - 1];

   msection_enter(&event->section);

   event->event_state = UP;

   if(msection_wq_notify(&event->section, &event->process_queue, TRUE)
      == EOK) {
      // There are processes waiting for event.
      // We are already woken up them, so just cleanup the process queue.
      pok_thread_id_t t = event->process_queue.first;

      do {
         msection_wq_del(&event->process_queue, t);

         t = event->process_queue.first;
      } while(t != JET_THREAD_ID_NONE);
   }

   msection_leave(&event->section);
   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname RESET_EVENT
 *
 * @description
 * Sets an event down (ARINC 653 service).
 *
 * @params
 * @table
 * @row{EVENT_ID, EVENT_ID_TYPE, [in] The event.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_events, arinc_event_t *, The events of the partition}
 * @row{nevents_used, size_t, The number of events created}
 * @endtable
 *
 * @locals
 * @table
 * @row{event, arinc_event_t *, The event}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p EVENT_ID is less than or equal to @p 0 or @p{(size_t)EVENT_ID} is
 *    greater than @p{nevents_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p event to the address of @p{arinc_events[EVENT_ID - 1]}.
 * 3. Call @p msection_enter() with the address of @p{event->section}.
 * 4. Set @p{event->event_state} to @p{DOWN}.
 * 5. Call @p msection_leave() with the address of @p{event->section}.
 * 6. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - msection_enter()
 * - msection_leave()
 */
void RESET_EVENT (EVENT_ID_TYPE EVENT_ID,
                  RETURN_CODE_TYPE *RETURN_CODE)
{
   if ((EVENT_ID <= 0) || ((size_t)EVENT_ID > nevents_used)) {
      // Incorrect event identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_event_t* event = &arinc_events[EVENT_ID - 1];

   msection_enter(&event->section);
   event->event_state = DOWN;
   msection_leave(&event->section);

   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname WAIT_EVENT
 *
 * @description
 * Waits for an event to be up (ARINC 653 service), up to a time-out; the
 * waiting processes are released in priority, then FIFO order (ARINC 653 1-4).
 *
 * @params
 * @table
 * @row{EVENT_ID, EVENT_ID_TYPE, [in] The event.}
 * @row{TIME_OUT, SYSTEM_TIME_TYPE, [in] The time-out (0: no wait).}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR, INVALID_PARAM, NOT_AVAILABLE, INVALID_MODE (waiting isn't
 *   allowed) or TIMED_OUT.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_events, arinc_event_t *, The events of the partition}
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition (current thread, threads, partition mode)}
 * @row{nevents_used, size_t, The number of events created}
 * @endtable
 *
 * @locals
 * @table
 * @row{event, arinc_event_t *, The event}
 * @row{t, pok_thread_id_t, The current process}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p EVENT_ID is less than or equal to @p 0 or @p{(size_t)EVENT_ID} is
 *    greater than @p{nevents_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p event to the address of @p{arinc_events[EVENT_ID - 1]}.
 * 3. Call @p msection_enter() with the address of @p{event->section}.
 * 4. If @p{event->event_state} is equal to @p{UP}:
 *    1. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 * 5. Otherwise, if @p TIME_OUT is equal to @p 0:
 *    1. Set @p{*RETURN_CODE} to @p{NOT_AVAILABLE}.
 * 6. Otherwise:
 *    1. Set @p t to @p kshd.current_thread_id.
 *    2. Call @p arinc_process_queue_add_common() with the arguments the address
 *       of @p{event->process_queue} and @p{PRIORITY}.
 *    3. Depending on @p{msection_wait(&event->section, TIME_OUT)}:
 *       1. Case @p{EOK}:
 *          1. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *          2. Leave the switch.
 *       2. Case @p{EDEADLK} or @p{ECANCELED}:
 *          1. Call @p msection_wq_del() with the arguments the address of
 *             @p{event->process_queue} and @p t.
 *          2. Set @p{*RETURN_CODE} to @p{INVALID_MODE}.
 *          3. Leave the switch.
 *       3. Case @p{ETIMEDOUT}:
 *          1. Call @p msection_wq_del() with the arguments the address of
 *             @p{event->process_queue} and @p t.
 *          2. Set @p{*RETURN_CODE} to @p{TIMED_OUT}.
 *          3. Leave the switch.
 *       4. Otherwise (default):
 *          1. Check that @p{FALSE} holds (assert_os: stop otherwise).
 *          2. Leave the switch.
 * 7. Call @p msection_leave() with the address of @p{event->section}.
 *
 * @calls
 * - msection_enter()
 * - arinc_process_queue_add_common()
 * - msection_wait()
 * - msection_wq_del()
 * - assertion_os_fail()
 * - msection_leave()
 */
void WAIT_EVENT (EVENT_ID_TYPE EVENT_ID,
                 SYSTEM_TIME_TYPE TIME_OUT,
                 RETURN_CODE_TYPE *RETURN_CODE)
{
   if ((EVENT_ID <= 0) || ((size_t)EVENT_ID > nevents_used)) {
      // Incorrect event identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_event_t* event = &arinc_events[EVENT_ID - 1];

   msection_enter(&event->section);

   if(event->event_state == UP) {
      // Event is already ready.
      *RETURN_CODE = NO_ERROR;
   }
   else if(TIME_OUT == 0)
   {
      // Event is DOWN but waiting is not requested.
      *RETURN_CODE = NOT_AVAILABLE;
   }
   else {
      // Event is DOWN and waiting is *requested* by the caller.
      // (whether waiting is *allowed* will be checked by the kernel.)
      pok_thread_id_t t = kshd.current_thread_id;

      /*
       * ARINC 1-4 explicitely says, that:
       * 
       * When processes are waiting on an event and another process sets
       * the event to up, then all the processes waiting on the event
       * become ready to run and are released on a priority followed by
       * FIFO (when priorities are equal) basis.
       */
      arinc_process_queue_add_common(&event->process_queue, PRIORITY);

      switch(msection_wait(&event->section, TIME_OUT))
      {
      case EOK:
         // Event become UP.
         *RETURN_CODE = NO_ERROR;
         break;
      case EDEADLK: // Waiting is not allowed
      case ECANCELED:
         // Thread has been STOP()-ed or [IPPC] server thread has been
         // cancelled.
         msection_wq_del(&event->process_queue, t);
         *RETURN_CODE = INVALID_MODE;
         break;
      case ETIMEDOUT:
         // Timeout
         msection_wq_del(&event->process_queue, t);
         *RETURN_CODE = TIMED_OUT;
         break;
      default:
         assert_os(FALSE);
         break;
      }
   }
   msection_leave(&event->section);
}

/**
 * @funcname GET_EVENT_ID
 *
 * @description
 * Returns the ID of an event by name (ARINC 653 service).
 *
 * @params
 * @table
 * @row{EVENT_NAME, const EVENT_NAME_TYPE, [in] The name.}
 * @row{EVENT_ID, EVENT_ID_TYPE *, [out] Where the ID is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_CONFIG.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_events, arinc_event_t *, The events of the partition}
 * @endtable
 *
 * @locals
 * @table
 * @row{event, arinc_event_t *, The event}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p find_event() with the argument @p EVENT_NAME, and store the result
 *    in @p event.
 * 2. If @p event is NULL:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_CONFIG}.
 *    2. Return.
 * 3. Set @p{*EVENT_ID} to @p{(event - arinc_events) + 1}.
 * 4. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - find_event()
 */
void GET_EVENT_ID (const EVENT_NAME_TYPE EVENT_NAME,
                   EVENT_ID_TYPE *EVENT_ID,
                   RETURN_CODE_TYPE *RETURN_CODE)
{

   arinc_event_t* event = find_event(EVENT_NAME);
   if(event == NULL) {
      *RETURN_CODE = INVALID_CONFIG;
      return;
   }

   *EVENT_ID = (event - arinc_events) + 1;
   *RETURN_CODE = NO_ERROR;
}

/**
 * @funcname GET_EVENT_STATUS
 *
 * @description
 * Returns the status of an event (ARINC 653 service): its state and the number
 * of waiting processes.
 *
 * @params
 * @table
 * @row{EVENT_ID, EVENT_ID_TYPE, [in] The event.}
 * @row{EVENT_STATUS, EVENT_STATUS_TYPE *, [out] Where the status is stored.}
 * @row{RETURN_CODE, RETURN_CODE_TYPE *, [out] Where the result is stored:
 *   NO_ERROR or INVALID_PARAM.}
 * @endtable
 *
 * @globals
 * @table
 * @row{arinc_events, arinc_event_t *, The events of the partition}
 * @row{nevents_used, size_t, The number of events created}
 * @endtable
 *
 * @locals
 * @table
 * @row{event, arinc_event_t *, The event}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. If @p EVENT_ID is less than or equal to @p 0 or @p{(size_t)EVENT_ID} is
 *    greater than @p{nevents_used}:
 *    1. Set @p{*RETURN_CODE} to @p{INVALID_PARAM}.
 *    2. Return.
 * 2. Set @p event to the address of @p{arinc_events[EVENT_ID - 1]}.
 * 3. Call @p msection_enter() with the address of @p{event->section}.
 * 4. Set @p{EVENT_STATUS->EVENT_STATE} to @p{event->event_state}.
 * 5. Call @p msection_wq_size() with the arguments the address of
 *    @p{event->section} and the address of @p{event->process_queue}, and store
 *    the result in @p{EVENT_STATUS->WAITING_PROCESSES}.
 * 6. Call @p msection_leave() with the address of @p{event->section}.
 * 7. Set @p{*RETURN_CODE} to @p{NO_ERROR}.
 *
 * @calls
 * - msection_enter()
 * - msection_wq_size()
 * - msection_leave()
 */
void GET_EVENT_STATUS (EVENT_ID_TYPE EVENT_ID,
                       EVENT_STATUS_TYPE *EVENT_STATUS,
                       RETURN_CODE_TYPE *RETURN_CODE)
{
   if ((EVENT_ID <= 0) || ((size_t)EVENT_ID > nevents_used)) {
      // Incorrect event identificator.
      *RETURN_CODE = INVALID_PARAM;
      return;
   }

   arinc_event_t* event = &arinc_events[EVENT_ID - 1];

   msection_enter(&event->section);
   EVENT_STATUS->EVENT_STATE = event->event_state;
   EVENT_STATUS->WAITING_PROCESSES = msection_wq_size(&event->section,
      &event->process_queue);

   msection_leave(&event->section);

   *RETURN_CODE = NO_ERROR;
}

#endif
