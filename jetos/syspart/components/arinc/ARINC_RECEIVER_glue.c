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
 * removed, and was called ARINC_RECEIVER_gen.c. The layout is that of the other
 * files, and the parameters have names of their own (they were arg1, arg2,
 * ...).
 */

/**
 * @file
 * The glue code of the component ARINC_RECEIVER: the wrappers of its in ports,
 * and its init and activity functions.
 */

#include <lib/common.h>

#include "ARINC_RECEIVER.h"

/*
 * MISRA C:2025 Rule 11.5 deviation (this file): a port passes the component as
 * a self_t * (void *), which the wrappers convert to the type of the component.
 */

/**
 * @funcname wrapper_arinc_receive_message
 *
 * @description
 * The handle operation of the in port portA: calls arinc_receive_message() of
 * the component.
 *
 * @params
 * @table
 * @row{self, self_t *, [in] The component.}
 * @row{payload, const char *, [in] The message.}
 * @row{payload_size, size_t, [in] Its length.}
 * @endtable
 *
 * @return The result of arinc_receive_message().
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
 * 1. Call @p arinc_receive_message() with the arguments
 *    @p{(ARINC_RECEIVER *)self}, @p payload and @p payload_size, and return its
 *    result.
 *
 * @calls
 * - arinc_receive_message()
 */
static int32_t wrapper_arinc_receive_message(self_t *self, const char *payload,
    size_t payload_size)
{
    return arinc_receive_message((ARINC_RECEIVER *)self, payload, payload_size);
}

/**
 * @funcname __ARINC_RECEIVER_init__
 *
 * @description
 * Initializes the component (from the glue code at partition start): the
 * operations of its in ports, then its init function arinc_receiver_init().
 *
 * @params
 * @table
 * @row{self, ARINC_RECEIVER *, [in,out] The component.}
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
 * 1. Set @p{self->in.portA.ops.handle} to @p{wrapper_arinc_receive_message}.
 * 2. Call @p arinc_receiver_init() with the argument @p self.
 *
 * @calls
 * - arinc_receiver_init()
 */
void __ARINC_RECEIVER_init__(ARINC_RECEIVER *self)
{
    self->in.portA.ops.handle = wrapper_arinc_receive_message;

    arinc_receiver_init(self);
}

/**
 * @funcname __ARINC_RECEIVER_activity__
 *
 * @description
 * One step of the component's activity (called in the loop of the glue code):
 * the component has none.
 *
 * @params
 * @table
 * @row{self, ARINC_RECEIVER *, [in] The component.}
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
 * 1. Do nothing.
 *
 * @calls
 * None.
 */
void __ARINC_RECEIVER_activity__(ARINC_RECEIVER *self)
{
    (void) self; // the component has no activity
}
