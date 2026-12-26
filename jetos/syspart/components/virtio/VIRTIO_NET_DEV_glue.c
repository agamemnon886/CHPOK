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
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types in
 * the generated code are replaced with the fixed-width types from
 * <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: discarded
 * printf() results are cast to void; the static wrappers aren't named with
 * reserved identifiers.
 *
 * Modified by Kirill Brazhnikov, 2026-11-07: the activity function of a
 * component without an activity discards its unused parameter.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions (the format of the function documentation, see
 * README.md).
 *
 * Modified by Kirill Brazhnikov, 2026-11-11: in @design, each string
 * literal of the "WRONG CONFIG" message is a code span of its own; the
 * parameters' directions come from the interface (args_dir).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the enum types are named with _e:
 * ret_e (was ret_t).
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function headers use the
 * shorthand commands of misc/docs/Doxyfile.common (@p, @table, @row,
 * @endtable) and name the functions without backticks in @funcname and
 * @calls.
 *
 * Modified by Kirill Brazhnikov, 2026-12-12: the functions of the components
 * return int32_t, EOK or an error number of <errno.h>, instead of ret_e.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: this file is a source now. It was
 * generated from config.yaml and misc/templates/component.c.tpl, which are
 * removed, and was called VIRTIO_NET_DEV_gen.c.
 */

/**
 * @file
 * The glue code of the component VIRTIO_NET_DEV: the wrappers of its
 * in ports, the calls of its out ports, and its init and activity
 * functions.
 */

#include <lib/common.h>
#include "VIRTIO_NET_DEV.h"






/**
 * @funcname wrapper_send_frame
 *
 * @description
 * The send operation of the in port portA: calls
 * send_frame() of the component.
 *
 * @params
 * @table
 * @row{arg0, self_t *, [in,out] The component.}
 * @row{arg1, char *, [in,out] Argument 1 of send.}
 * @row{arg2, size_t, [in] Argument 2 of send.}
 * @row{arg3, size_t, [in] Argument 3 of send.}
 * @endtable
 *
 * @return The result of send_frame().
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
 * 1. Call @p send_frame() with the arguments
 *    @p{(VIRTIO_NET_DEV*) arg0},
 *    @p{arg1},
 *    @p{arg2} and
 *    @p{arg3}, and return its result.
 *
 * @calls
 * - send_frame()
 */
    static int32_t wrapper_send_frame(
        self_t *arg0, char * arg1, size_t arg2, size_t arg3)
    {
        return send_frame((VIRTIO_NET_DEV*) arg0, arg1, arg2, arg3);
    }

/**
 * @funcname wrapper_flush_send
 *
 * @description
 * The flush operation of the in port portA: calls
 * flush_send() of the component.
 *
 * @params
 * @table
 * @row{arg0, self_t *, [in] The component.}
 * @endtable
 *
 * @return The result of flush_send().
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
 * 1. Call @p flush_send() with the argument
 *    @p{(VIRTIO_NET_DEV*) arg0}, and return its result.
 *
 * @calls
 * - flush_send()
 */
    static int32_t wrapper_flush_send(
        self_t *arg0)
    {
        return flush_send((VIRTIO_NET_DEV*) arg0);
    }



/**
 * @funcname VIRTIO_NET_DEV_call_portB_handle
 *
 * @description
 * Calls the handle operation of the component linked to the out
 * port portB; a port that
 * isn't linked is reported (a configuration error).
 *
 * @params
 * @table
 * @row{self, VIRTIO_NET_DEV *, [in] The component.}
 * @row{arg1, const char *, [in] Argument 1 of handle.}
 * @row{arg2, size_t, [in] Argument 2 of handle.}
 * @endtable
 *
 * @return The result of the operation.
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
 * 1. If @p{self->out.portB.ops} is NULL:
 *    1. Call @p printf() with the argument
 *       @p{"WRONG CONFIG: out port portB of component "}
 *       @p{"VIRTIO_NET_DEV was not initialized\n"}.
 * 2. Call the function @p{self->out.portB.ops->handle} with the arguments
 *    @p{self->out.portB.owner},
 *    @p{arg1} and
 *    @p{arg2}, and return its result.
 *
 * @calls
 * - printf()
 * - `self->out.portB.ops->handle()` (indirect)
 */
      int32_t VIRTIO_NET_DEV_call_portB_handle(VIRTIO_NET_DEV *self, const char * arg1, size_t arg2)
      {
         if (self->out.portB.ops == NULL) {
             (void) printf("WRONG CONFIG: out port portB of component "
                           "VIRTIO_NET_DEV was not initialized\n");
             //fatal_error?
         }
         return self->out.portB.ops->handle(self->out.portB.owner, arg1, arg2);
      }


/**
 * @funcname __VIRTIO_NET_DEV_init__
 *
 * @description
 * Initializes the component (from the glue code at partition start): the
 * operations of its in ports, then its init
 * function virtio_init().
 *
 * @params
 * @table
 * @row{self, VIRTIO_NET_DEV *, [in,out] The component.}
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
 * 1. Set @p{self->in.portA.ops.send} to @p{wrapper_send_frame}.
 * 2. Set @p{self->in.portA.ops.flush} to @p{wrapper_flush_send}.
 * 3. Call @p virtio_init() with the argument @p self.
 *
 * @calls
 * - virtio_init()
 */
void __VIRTIO_NET_DEV_init__(VIRTIO_NET_DEV *self)
{
            self->in.portA.ops.send = wrapper_send_frame;
            self->in.portA.ops.flush = wrapper_flush_send;

        virtio_init(self);
}

/**
 * @funcname __VIRTIO_NET_DEV_activity__
 *
 * @description
 * One step of the component's activity (called in the loop of the glue
 * code): its activity function
 * virtio_receive_activity().
 *
 * @params
 * @table
 * @row{self, VIRTIO_NET_DEV *, [in,out] The component.}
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
 * 1. Call @p virtio_receive_activity() with the argument @p self.
 *
 * @calls
 * - virtio_receive_activity()
 */
void __VIRTIO_NET_DEV_activity__(VIRTIO_NET_DEV *self)
{
        virtio_receive_activity(self);
}
