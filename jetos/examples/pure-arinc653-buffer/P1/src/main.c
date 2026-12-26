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
 * Modified by Kirill Brazhnikov, 2026-11-07: the buffer name is passed as
 * a BUFFER_NAME_TYPE (the APEX services read all MAX_NAME_LENGTH
 * characters).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the entry points of processes are
 * converted to SYSTEM_ADDRESS_TYPE with a cast.
 */

#include <stdio.h>
#include <string.h>
#include <arinc653/buffer.h>
#include <arinc653/partition.h>
#include <arinc653/time.h>

static BUFFER_ID_TYPE global_buffer_id;

static void first_process(void)
{
    RETURN_CODE_TYPE ret;
    int32_t i = 0;
    while (1) {
        SEND_BUFFER(global_buffer_id, (MESSAGE_ADDR_TYPE) &i, sizeof(i), 0, &ret);
        if (ret != NO_ERROR) {
            printf("couldn't send to the buffer: %d\n", (int) ret);
            break;
        } 
        i++;
        TIMED_WAIT(1000000000LL, &ret);
    }
}

static void second_process(void)
{
    RETURN_CODE_TYPE ret;
    while (1) {
        int32_t i;
        MESSAGE_SIZE_TYPE len;

        RECEIVE_BUFFER(global_buffer_id, INFINITE_TIME_VALUE, (MESSAGE_ADDR_TYPE) &i, &len, &ret);

        if (ret != NO_ERROR) {
            printf("couldn'd receive from the buffer: %d\n", (int) ret);
            break;
        }
        printf("received message %d\n", i);
    }
    STOP_SELF();
}

 

static int32_t real_main(void)
{
    static const BUFFER_NAME_TYPE buffer_name = "foo";
    RETURN_CODE_TYPE ret;
    BUFFER_ID_TYPE id;
    PROCESS_ID_TYPE pid;
    PROCESS_ATTRIBUTE_TYPE process_attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = 8096, // the only accepted stack size!
        .BASE_PRIORITY = MIN_PRIORITY_VALUE,
        .DEADLINE = SOFT,
    };

    // create buffer
    CREATE_BUFFER(buffer_name, sizeof(int32_t), 10, FIFO, &id, &ret);
    if (ret != NO_ERROR) {
        printf("error creating a buffer: %d\n", (int) ret);
        return 1;
    } else {
        printf("buffer successfully created\n");
    }
    global_buffer_id = id;

    // create process 1
    process_attrs.ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) first_process;
    strncpy(process_attrs.NAME, "process 1", sizeof(PROCESS_NAME_TYPE));

    CREATE_PROCESS(&process_attrs, &pid, &ret);
    if (ret != NO_ERROR) {
        printf("couldn't create process 1: %d\n", (int) ret);
        return 1;
    } else {
        printf("process 1 created\n");
    }
    
    START(pid, &ret);
    if (ret != NO_ERROR) {
        printf("couldn't start process 1: %d\n", (int) ret);
        return 1;
    } else {
        printf("process 1 \"started\" (it won't actually run until operating mode becomes NORMAL)\n");
    }

    // create process 2
    process_attrs.ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) second_process;
    strncpy(process_attrs.NAME, "process 2", sizeof(PROCESS_NAME_TYPE));

    CREATE_PROCESS(&process_attrs, &pid, &ret);
    if (ret != NO_ERROR) {
        printf("couldn't create process 2: %d\n", (int) ret);
        return 1;
    } else {
        printf("process 2 created\n");
    }

    START(pid, &ret);
    if (ret != NO_ERROR) {
        printf("couldn't start process 2: %d\n", (int) ret);
        return 1;
    } else {
        printf("process 2 \"started\" (it won't actually run until operating mode becomes NORMAL)\n");
    }

    // transition to NORMAL operating mode
    // N.B. if everything is OK, this never returns
    SET_PARTITION_MODE(NORMAL, &ret);

    if (ret != NO_ERROR) {
        printf("couldn't transit to normal operating mode: %d\n", (int) ret);
    } 

    STOP_SELF();
    return 0;
}

void main(void) {
    real_main();
    STOP_SELF();
}  
