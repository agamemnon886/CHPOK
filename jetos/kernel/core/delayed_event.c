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
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; essentially Boolean conditions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the insertion
 * loop has a single loop counter; increments and assignments are separate
 * statements; the unused queue parameter of delayed_event_remove() is
 * cast to void.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: struct delayed_event and struct
 * delayed_event_queue are typedefs, delayed_event_t and delayed_event_queue_t.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 *
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 *
 * Modified by Kirill Brazhnikov, 2026-11-17: low level requirements of one
 * behaviour each; code that compiles to nothing (assertions, (void) x;,
 * empty branches) is left out of the design; requirements with more than one
 * "shall" are split into requirements of one "shall" each, and the high level
 * requirements trace to the system requirements split in the same way.
 *
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 *
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

/**
 * @file
 * Delayed events: a queue of events sorted by their time, each processed
 * by its callback when the time comes.
 */

#include <core/delayed_event.h>
#include <libc.h>

/**
 * @funcname delayed_event_queue_init
 *
 * @description
 * Initializes a queue of delayed events, empty.
 *
 * @params
 * @table
 * @row{q, delayed_event_queue_t *, [out] The queue.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_INIT_01}:
 *   @p delayed_event_queue_init() shall make a queue of delayed events empty.
 *   @traced_from{SRQ_JET_TIME_005}
 *   @traces_to{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_INIT_01}:
 *   @p delayed_event_queue_init() shall set the first event of the queue to
 *   NULL.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_INIT_01}
 *
 * @design
 * 1. Set @p{q->first_event} to @p NULL.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_INIT_01}
 *
 * @calls
 * None.
 */
void delayed_event_queue_init(delayed_event_queue_t* q)
{
    q->first_event = NULL;
}

/**
 * @funcname delayed_event_queue_check
 *
 * @description
 * Processes the events of a queue whose time has come: each one is removed from
 * the queue and its callback called.
 *
 * @params
 * @table
 * @row{q, delayed_event_queue_t *, [in,out] The queue.}
 * @row{time, pok_time_t, [in] The current time.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{event, delayed_event_t *, The first event of the queue}
 * @row{next_event, delayed_event_t *, The event after it}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_01}:
 *   @p delayed_event_queue_check() shall take out of a queue each event whose
 *   time is not later than the given time, in the order of the queue, and call
 *   its callback.
 *   @traced_from{SRQ_JET_TIME_008}
 *   @traces_to{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_01,
 *     LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_02,
 *     LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_03}
 *
 * @llr
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_01}: If @p first_event
 *   of @p q is NULL or its @p timepoint is greater than @p{time},
 *   @p delayed_event_queue_check() shall return without calling a callback and
 *   leave the queue as it is.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_01}
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_02}: If @p timepoint of
 *   the first event of @p q is not greater than @p{time},
 *   @p delayed_event_queue_check() shall set @p first_event of @p q to
 *   @p next_event of that event, set its @p pprev_event to NULL, call its
 *   @p process_event once with its @p handler_id, and then go on with the new
 *   first event of @p q.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_01}
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_03}: If and only if
 *   @p next_event of that event is not NULL, @p delayed_event_queue_check()
 *   shall set @p pprev_event of the next event to the address of @p first_event
 *   of @p q, before the callback.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_01}
 *
 * @design
 * 1. Set @p event to @p{q->first_event}.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_01},
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_02}
 * 2. While @p event is not NULL:
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_01},
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_02},
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_03}
 *    1. If @p{event->timepoint} is greater than @p{time}:
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_01}
 *       1. Leave the loop.
 *    2. Set @p next_event to @p{event->next_event}.
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_02}
 *    3. Set @p{q->first_event} to @p next_event.
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_02}
 *    4. If @p next_event is not NULL:
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_03}
 *       1. Set @p{next_event->pprev_event} to the address of
 *          @p{q->first_event}.
 *    5. Set @p{event->pprev_event} to @p NULL.
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_02}
 *    6. Call the function @p{event->process_event} with the argument
 *       @p{event->handler_id}.
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_02}
 *    7. Set @p event to @p{q->first_event}.
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_CHECK_02}
 *
 * @calls
 * - @p{event->process_event()} (indirect)
 */
void delayed_event_queue_check(delayed_event_queue_t* q,
    pok_time_t time)
{
    delayed_event_t* event = q->first_event;
    while(event != NULL)
    {
        if(event->timepoint > time) {
            break;
        }

        delayed_event_t* next_event = event->next_event;

        q->first_event = next_event;
        if(next_event != NULL) {
            next_event->pprev_event = &q->first_event;
        }

        event->pprev_event = NULL;

        event->process_event(event->handler_id);

        event = q->first_event;
    }
}

/**
 * @funcname delayed_event_init
 *
 * @description
 * Initializes a delayed event, not in any queue.
 *
 * @params
 * @table
 * @row{event, delayed_event_t *, [out] The event.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_DELAYED_EVENT_DELAYED_EVENT_INIT_01}: @p delayed_event_init()
 *   shall make a delayed event one that is in no queue.
 *   @traced_from{SRQ_JET_TIME_005}
 *   @traces_to{LLRQ_DELAYED_EVENT_DELAYED_EVENT_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_INIT_01}: @p delayed_event_init()
 *   shall set the link of the event to the previous one to NULL.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_INIT_01}
 *
 * @design
 * 1. Set @p{event->pprev_event} to @p NULL.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_INIT_01}
 *
 * @calls
 * None.
 */
void delayed_event_init(delayed_event_t* event)
{
    event->pprev_event = NULL;
}

/**
 * @funcname delayed_event_add
 *
 * @description
 * Puts an event into a queue for a time (moving it if it was queued already),
 * after the events of the same or an earlier time.
 *
 * @params
 * @table
 * @row{q, delayed_event_queue_t *, [in,out] The queue.}
 * @row{event, delayed_event_t *, [in,out] The event.}
 * @row{timepoint, pok_time_t, [in] The time of the event.}
 * @row{handler_id, uint16_t, [in] The ID passed to the callback.}
 * @row{process_event, process_event_t, [in] The callback.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{insertion_point, delayed_event_t **, The link where the event is
 *   inserted}
 * @row{next_event, delayed_event_t *, The event after the insertion point}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01}: @p delayed_event_add()
 *   shall put an event into a queue for a time, with its callback and handler
 *   ID, after the events of the same or an earlier time.
 *   @traced_from{SRQ_JET_TIME_005, SRQ_JET_TIME_008}
 *   @traces_to{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_03,
 *     LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_04,
 *     LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_05}
 * - @hlrid{HLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_02}: @p delayed_event_add()
 *   shall first take an event that is already queued out of its queue.
 *   @traced_from{SRQ_JET_TIME_005}
 *   @traces_to{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01,
 *     LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_02}
 *
 * @llr
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01}: If and only if
 *   @p pprev_event of @p event is not NULL, @p delayed_event_add() shall first
 *   take the event out of its queue: set the link at @p pprev_event to
 *   @p next_event of the event, and @p pprev_event to NULL.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_02}
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_02}: If @p pprev_event of
 *   @p event and its @p next_event are not NULL, @p delayed_event_add() shall
 *   set @p pprev_event of that next event to @p pprev_event of @p event when it
 *   takes the event out.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_02}
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_03}: @p delayed_event_add()
 *   shall set @p timepoint, @p handler_id and @p process_event of @p event to
 *   the arguments of the same names.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01}
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_04}: @p delayed_event_add()
 *   shall insert @p event into @p q before the first event whose @p timepoint
 *   is greater than @p timepoint, or at the end of @p q if there is none: set
 *   @p next_event of @p event to that event (or NULL), its @p pprev_event to
 *   the address of the link that pointed to that event (@p first_event of @p q
 *   or @p next_event of the event before), and that link to @p event.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01}
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_05}: If and only if there is
 *   such a later event, @p delayed_event_add() shall set its @p pprev_event to
 *   the address of @p next_event of @p event.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01}
 *
 * @design
 * 1. If @p{event->pprev_event} is not NULL:
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01},
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_02}
 *    1. Set @p next_event to @p{event->next_event}.
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01}
 *    2. Set @p{*(event->pprev_event)} to @p next_event.
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01}
 *    3. If @p next_event is not NULL:
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_02}
 *       1. Set @p{next_event->pprev_event} to @p{event->pprev_event}.
 *    4. Set @p{event->pprev_event} to @p NULL.
 *       @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_01}
 * 2. Set @p{event->timepoint} to @p timepoint.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_03}
 * 3. Set @p{event->handler_id} to @p handler_id.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_03}
 * 4. Set @p{event->process_event} to @p process_event.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_03}
 * 5. Set @p insertion_point to the address of @p{q->first_event}.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_04}
 * 6. Set @p next_event to the value at @p insertion_point.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_04}
 * 7. While @p next_event is not NULL and @p{next_event->timepoint} is less than
 *    or equal to @p{timepoint}:
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_04}
 *    1. Set @p insertion_point to the address of @p{next_event->next_event}.
 *    2. Set @p next_event to the value at @p insertion_point.
 * 8. Set @p{event->next_event} to @p next_event.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_04}
 * 9. Set @p{event->pprev_event} to @p insertion_point.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_04}
 * 10. Set @p{*insertion_point} to @p event.
 *     @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_04}
 * 11. If @p next_event is not NULL:
 *     @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_ADD_05}
 *     1. Set @p{next_event->pprev_event} to the address of
 *        @p{event->next_event}.
 *
 * @calls
 * None.
 */
void delayed_event_add(delayed_event_queue_t* q,
    delayed_event_t* event, pok_time_t timepoint,
    uint16_t handler_id, process_event_t process_event)
{
    delayed_event_t* next_event;

    /*
     * Remove event from queue, if it was.
     */
    if(event->pprev_event != NULL)
    {
        next_event = event->next_event;

        *(event->pprev_event) = next_event;
        if(next_event != NULL) {
            next_event->pprev_event = event->pprev_event;
        }

        event->pprev_event = NULL;
    }

    event->timepoint = timepoint;
    event->handler_id = handler_id;
    event->process_event = process_event;


    // Insert before the first event which is later than this one.
    delayed_event_t** insertion_point = &q->first_event;
    next_event = *insertion_point;
    while((next_event != NULL) && (next_event->timepoint <= timepoint))
    {
        insertion_point = &next_event->next_event;
        next_event = *insertion_point;
    }

    event->next_event = next_event;
    event->pprev_event = insertion_point;

    *insertion_point = event;
    if(next_event != NULL) {
        next_event->pprev_event = &event->next_event;
    }

}

/**
 * @funcname delayed_event_remove
 *
 * @description
 * Removes an event from its queue, if it is queued.
 *
 * @params
 * @table
 * @row{q, delayed_event_queue_t *, [in] The queue (not used: the event knows
 *   its place).}
 * @row{event, delayed_event_t *, [in,out] The event.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{next_event, delayed_event_t *, The event after it}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_01}:
 *   @p delayed_event_remove() shall take an event out of its queue, and do
 *   nothing for an event that is in no queue.
 *   @traced_from{SRQ_JET_TIME_005}
 *   @traces_to{LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_01,
 *     LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_02,
 *     LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_03}
 *
 * @llr
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_01}: If @p pprev_event of
 *   @p event is NULL, @p delayed_event_remove() shall return and leave the
 *   queue as it is.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_01}
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_02}: If @p pprev_event of
 *   @p event is not NULL, @p delayed_event_remove() shall set the link at
 *   @p pprev_event to @p next_event of @p event, and then @p pprev_event of
 *   @p event to NULL.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_01}
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_03}: If @p pprev_event of
 *   @p event and its @p next_event are not NULL, @p delayed_event_remove()
 *   shall set @p pprev_event of that next event to @p pprev_event of @p event.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_01}
 *
 * @design
 * 1. If @p{event->pprev_event} is NULL:
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_01}
 *    1. Return.
 * 2. Set @p next_event to @p{event->next_event}.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_02}
 * 3. Set @p{*(event->pprev_event)} to @p next_event.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_02}
 * 4. If @p next_event is not NULL:
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_03}
 *    1. Set @p{next_event->pprev_event} to @p{event->pprev_event}.
 * 5. Set @p{event->pprev_event} to @p NULL.
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_REMOVE_02}
 *
 * @calls
 * None.
 */
void delayed_event_remove(delayed_event_queue_t* q,
    delayed_event_t* event)
{
    (void) q; // The event knows its place in the queue.

    if(event->pprev_event == NULL) {
        return; // Event is not in the queue.
    }

    delayed_event_t* next_event = event->next_event;

    *(event->pprev_event) = next_event;
    if(next_event != NULL) {
        next_event->pprev_event = event->pprev_event;
    }

    event->pprev_event = NULL;
}

/**
 * @funcname delayed_event_queue_get_check_time
 *
 * @description
 * Returns the time of the first event of a queue: when the queue must be
 * checked next.
 *
 * @params
 * @table
 * @row{q, delayed_event_queue_t *, [in] The queue.}
 * @endtable
 *
 * @return The time of the first event, or 0 if the queue is empty.
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_01}: If a
 *   queue of delayed events is not empty,
 *   @p delayed_event_queue_get_check_time() shall return the time of its first
 *   event, at which the queue must next be checked.
 *   @traced_from{SRQ_JET_TIME_008}
 *   @traces_to{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_01}
 * - @hlrid{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_02}: If a
 *   queue of delayed events is empty, @p delayed_event_queue_get_check_time()
 *   shall return 0.
 *   @traced_from{SRQ_JET_TIME_008}
 *   @traces_to{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_02}
 *
 * @llr
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_01}: If
 *   @p first_event of @p q is not NULL, @p delayed_event_queue_get_check_time()
 *   shall return its @p timepoint.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_01}
 * - @llrid{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_02}: If
 *   @p first_event of @p q is NULL, @p delayed_event_queue_get_check_time()
 *   shall return 0.
 *   @traced_from{HLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_02}
 *
 * @design
 * 1. If @p{q->first_event} is not NULL:
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_01}
 *    1. Return @p{q->first_event->timepoint}.
 * 2. Otherwise:
 *    @llrref{LLRQ_DELAYED_EVENT_DELAYED_EVENT_QUEUE_GET_CHECK_TIME_02}
 *    1. Return @p 0.
 *
 * @calls
 * None.
 */
pok_time_t delayed_event_queue_get_check_time(delayed_event_queue_t* q)
{
    if(q->first_event != NULL) {
        return q->first_event->timepoint;
    }
    else {
        return 0;
    }
}
