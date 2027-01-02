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
 *
 * Modified by Kirill Brazhnikov, 2027-01-01: mq_close() and mq_unlink(). A
 * queue that has been removed can be created again.
 *
 * Modified by Kirill Brazhnikov, 2027-01-02: umask() counts for the permissions
 * of a new queue.
 */

/*
	The message queues of libc. The configuration of the partition lists
	their names (Message_Queues) and how many messages of which length each
	one can hold, and the build reserves the memory for them:
	posix_config_queues. Each partition has its own ones. A queue exists
	from the first mq_open() that creates it until mq_unlink() removes it.
	After that, those who have it open can still use it: until the last
	descriptor is closed, its memory isn't free for a new queue.
*/

/**
 * @file
 * mq_open(), mq_close() and mq_unlink() of libc, and the table of the
 * descriptors of message queues.
 */

/*
	MISRA C:2025 Rule 17.1 deviation (this file): mq_open() takes variable
	arguments, as in the standard.
*/

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <mqueue.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <kernel_shared_data.h>
#include <msection.h>
#include <posix_config.h>
#include "../file/file_internal.h"
#include "../pthread/pthread_internal.h"
#include "mqueue_internal.h"

// What the descriptors of message queues are for: one place for each
// descriptor of the partition.
static __libc_queue_use_t uses[OPEN_MAX];

/**
 * @funcname __libc_queue_find
 *
 * @description
 * Finds out what a descriptor of a message queue is for. Called in the critical
 * section of the threads.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor. It can be any number.}
 * @endtable
 *
 * @return What it is for, or NULL if it isn't a descriptor of a message queue.
 *
 * @globals
 * @table
 * @row{uses, __libc_queue_use_t[], What the descriptors of message queues are
 *   for}
 * @endtable
 *
 * @locals
 * @table
 * @row{descriptor, const __libc_descriptor_t, What the number refers to}
 * @row{use, __libc_queue_use_t *, The address to return}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_01}: If @p mqdes is a descriptor
 *   that @p mq_open() has returned and @p mq_close() has not closed,
 *   @p{__libc_queue_find()} shall return what it is for.
 *   @traced_from{SRQ_LIBC_MQ_007}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_01}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_02}: If @p mqdes is no such
 *   descriptor, @p{__libc_queue_find()} shall return NULL.
 *   @traced_from{SRQ_LIBC_MQ_007}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_01}: If
 *   @p{__libc_descriptor_look()} gives the type @p{DESCRIPTOR_QUEUE} for
 *   @p{mqdes}, @p{__libc_queue_find()} shall return the address of the element
 *   @p mqdes of @p{uses}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_01}
 * - @llrid{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_02}: If
 *   @p{__libc_descriptor_look()} gives another type for @p{mqdes},
 *   @p{__libc_queue_find()} shall return NULL.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_02}
 *
 * @design
 * 1. Set @p descriptor to @p{__libc_descriptor_look(mqdes)}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_02}
 * 2. Set @p use to NULL. @llrref{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_02}
 * 3. If @p{descriptor.type} is equal to @p{DESCRIPTOR_QUEUE}:
 *    @llrref{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_01}
 *    1. Set @p use to the address of @p{uses[mqdes]}.
 * 4. Return @p use. @llrref{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN___LIBC_QUEUE_FIND_02}
 *
 * @calls
 * - `__libc_descriptor_look()`
 */
__libc_queue_use_t *__libc_queue_find(mqd_t mqdes)
{
    const __libc_descriptor_t descriptor = __libc_descriptor_look(mqdes);
    __libc_queue_use_t *use = NULL;

    if (descriptor.type == DESCRIPTOR_QUEUE) {
        use = &uses[mqdes];
    }

    return use;
}

/**
 * @funcname find_name
 *
 * @description
 * Finds a message queue in the configuration of the partition. Capital and
 * small letters are different.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name.}
 * @endtable
 *
 * @return What libc keeps for the message queue, or NULL if the configuration
 *         doesn't have the name.
 *
 * @globals
 * @table
 * @row{posix_config_queues, __libc_queue_t[], The message queues of the
 *   partition}
 * @row{posix_config_queues_n, const uint32_t, How many there are}
 * @endtable
 *
 * @locals
 * @table
 * @row{found, __libc_queue_t *, What libc keeps for the message queue}
 * @row{i, uint32_t, The index of a message queue}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_FIND_NAME_01}: If the configuration of the
 *   partition lists a message queue with the name @p name, @p find_name() shall
 *   return what the library keeps for it.
 *   @traced_from{SRQ_LIBC_MQ_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_FIND_NAME_01}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_FIND_NAME_02}: If the configuration of the
 *   partition lists no message queue with the name @p name, @p find_name()
 *   shall return NULL.
 *   @traced_from{SRQ_LIBC_MQ_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_FIND_NAME_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_OPEN_FIND_NAME_01}: If @p strcmp() returns 0 for
 *   @p name of one of the first @p{posix_config_queues_n} elements of
 *   @p{posix_config_queues} and @p name, @p find_name() shall return the
 *   address of this element.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_FIND_NAME_01}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_FIND_NAME_02}: If @p strcmp() returns 0 for none
 *   of these elements, or if there are none, @p find_name() shall return NULL.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_FIND_NAME_02}
 *
 * @design
 * 1. Set @p found to NULL. @llrref{LLRQ_LIBC_MQ_OPEN_FIND_NAME_02}
 * 2. Set @p i to @p{0U}; then while @p i is less than
 *    @p{posix_config_queues_n}, repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_MQ_OPEN_FIND_NAME_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_FIND_NAME_02}
 *    1. If @p{strcmp(posix_config_queues[i].name, name)} is equal to @p 0:
 *       @llrref{LLRQ_LIBC_MQ_OPEN_FIND_NAME_01}
 *       1. Set @p found to the address of @p{posix_config_queues[i]}.
 * 3. Return @p found. @llrref{LLRQ_LIBC_MQ_OPEN_FIND_NAME_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_FIND_NAME_02}
 *
 * @calls
 * - strcmp()
 */
static __libc_queue_t *find_name(const char *name)
{
    __libc_queue_t *found = NULL;

    for (uint32_t i = 0U; i < posix_config_queues_n; i++) {
        if (strcmp(posix_config_queues[i].name, name) == 0) {
            found = &posix_config_queues[i];
        }
    }

    return found;
}

/**
 * @funcname is_permitted
 *
 * @description
 * Tells whether the permissions of a message queue allow an access mode. All
 * partitions are the same user, which owns the queue, so only the bits of the
 * owner count.
 *
 * @params
 * @table
 * @row{mode, mode_t, [in] The permissions.}
 * @row{access_mode, unsigned int, [in] The access mode: O_RDONLY, O_WRONLY or
 *   O_RDWR.}
 * @endtable
 *
 * @return true if they do, false if not.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{needed, mode_t, The bits that have to be set}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_IS_PERMITTED_01}: If @p mode allows the owner
 *   everything that @p access_mode asks for (to read, which means to receive,
 *   and to write, which means to send), @p is_permitted() shall return true.
 *   @traced_from{SRQ_LIBC_MQ_006}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_01,
 *     LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_02, LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_03}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_IS_PERMITTED_02}: If @p mode does not allow the
 *   owner everything that @p access_mode asks for, @p is_permitted() shall
 *   return false.
 *   @traced_from{SRQ_LIBC_MQ_006}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_01,
 *     LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_02, LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_01}: If @p access_mode is
 *   @p{O_RDONLY}, @p is_permitted() shall return true if @p{S_IRUSR} is set in
 *   @p mode, and false if it is not.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_IS_PERMITTED_01,
 *     HLRQ_LIBC_MQ_OPEN_IS_PERMITTED_02}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_02}: If @p access_mode is
 *   @p{O_WRONLY}, @p is_permitted() shall return true if @p{S_IWUSR} is set in
 *   @p mode, and false if it is not.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_IS_PERMITTED_01,
 *     HLRQ_LIBC_MQ_OPEN_IS_PERMITTED_02}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_03}: If @p access_mode is neither
 *   @p{O_RDONLY} nor @p{O_WRONLY}, @p is_permitted() shall return true if
 *   @p{S_IRUSR} and @p{S_IWUSR} are set in @p mode, and false if one of them is
 *   not.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_IS_PERMITTED_01,
 *     HLRQ_LIBC_MQ_OPEN_IS_PERMITTED_02}
 *
 * @design
 * 1. Set @p needed to @p{S_IRUSR | S_IWUSR}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_03}
 * 2. If @p access_mode is equal to @p{O_RDONLY}:
 *    @llrref{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_01}
 *    1. Set @p needed to @p{S_IRUSR}.
 * 3. Otherwise, if @p access_mode is equal to @p{O_WRONLY}:
 *    @llrref{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_02}
 *    1. Set @p needed to @p{S_IWUSR}.
 * 4. Return whether @p{mode & needed} is equal to @p needed.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_02},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_IS_PERMITTED_03}
 *
 * @calls
 * None.
 */
static bool is_permitted(mode_t mode, unsigned int access_mode)
{
    mode_t needed = S_IRUSR | S_IWUSR;

    if (access_mode == (unsigned int) O_RDONLY) {
        needed = S_IRUSR;
    } else if (access_mode == (unsigned int) O_WRONLY) {
        needed = S_IWUSR;
    } else {
        // It is for both.
    }

    return (mode & needed) == needed;
}

/**
 * @funcname create_queue
 *
 * @description
 * Creates a message queue, which is empty. Called in the critical section of
 * the threads.
 *
 * @params
 * @table
 * @row{queue, __libc_queue_t *, [in,out] The message queue, which doesn't
 *   exist. If it was removed, it can still have descriptors.}
 * @row{mode, mode_t, [in] Its permissions, before those of umask() are taken
 *   away.}
 * @row{attr, const struct mq_attr *, [in] How many messages of which length it
 *   can hold, both greater than 0, or NULL: as many and as long ones as the
 *   configuration says.}
 * @endtable
 *
 * @return 0, or ENOSPC if the configuration doesn't have so much memory for the
 *         queue, or if a removed queue with its name still uses this memory.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{i, uint32_t, The index of a place}
 * @row{max_count, size_t, How many messages the queue can hold}
 * @row{max_size, size_t, How long a message can be}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01}: If @p attr is NULL,
 *   @p create_queue() shall create the message queue, without messages, for the
 *   number and the length of messages that the configuration of the partition
 *   gives, with the permissions of @p mode but those that @p umask() has taken
 *   away, and return 0.
 *   @traced_from{SRQ_LIBC_MQ_005, SRQ_LIBC_MQ_006, SRQ_LIBC_FILE_025}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01,
 *     LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02, LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_05}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02}: If @p attr is not NULL and its
 *   @p mq_maxmsg and @p mq_msgsize are not greater than the numbers of the
 *   configuration, @p create_queue() shall create the message queue, without
 *   messages, for as many messages of this length, with the permissions of
 *   @p mode but those that @p umask() has taken away, and return 0.
 *   @traced_from{SRQ_LIBC_MQ_005, SRQ_LIBC_MQ_006, SRQ_LIBC_FILE_025}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01,
 *     LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_03, LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_05}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_03}: If @p attr is not NULL, and its
 *   @p mq_maxmsg or @p mq_msgsize is greater than the number of the
 *   configuration, @p create_queue() shall return @p{ENOSPC}, and the message
 *   queue does not exist.
 *   @traced_from{SRQ_LIBC_MQ_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_04}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_04}: If a removed message queue with
 *   this name is still open, @p create_queue() shall return @p{ENOSPC}, and
 *   leave this queue as it is for those who use it.
 *   @traced_from{SRQ_LIBC_MQ_030}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_04}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01}: If @p descriptors of @p queue is
 *   0, and @p attr is NULL, or its @p mq_msgsize is not greater than
 *   @p size_limit of @p queue and its @p mq_maxmsg not greater than
 *   @p{count_limit}, @p create_queue() shall set @p is_created of @p queue to
 *   true and its @p mode to the result of @p{__libc_file_mode()} for @p{mode},
 *   and return 0.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01,
 *     HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02}: If @p descriptors is 0 and
 *   @p attr is NULL, @p create_queue() shall set @p max_size of @p queue to its
 *   @p size_limit and @p max_count to its @p{count_limit}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_03}: If @p descriptors is 0, @p attr
 *   is not NULL and neither number is greater, @p create_queue() shall set
 *   @p max_size of @p queue to @p mq_msgsize and @p max_count to @p{mq_maxmsg}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_04}: If @p descriptors of @p queue is
 *   greater than 0, or @p attr is not NULL and its @p mq_msgsize is greater
 *   than @p size_limit or its @p mq_maxmsg greater than @p{count_limit},
 *   @p create_queue() shall return @p{ENOSPC} and leave @p queue as it is.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_03,
 *     HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_04}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_05}: If it returns 0,
 *   @p create_queue() shall have set @p count of @p queue and @p number of its
 *   first @p count_limit elements of @p places to 0.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01,
 *     HLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02}
 *
 * @design
 * 1. Set @p max_size to @p{queue->size_limit}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02}
 * 2. Set @p max_count to @p{queue->count_limit}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02}
 * 3. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01}
 * 4. If @p attr is not NULL: @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_03},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_04}
 *    1. Set @p max_size to @p{(size_t) attr->mq_msgsize}.
 *    2. Set @p max_count to @p{(size_t) attr->mq_maxmsg}.
 * 5. If @p{queue->descriptors} is greater than @p{0U}, @p max_size is greater
 *    than @p{queue->size_limit}, or @p max_count is greater than
 *    @p{queue->count_limit}: @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_04}
 *    1. Set @p error to @p{ENOSPC}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_03},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_05}
 *    1. Set @p i to @p{0U}; then while @p i is less than
 *       @p{queue->count_limit}, repeat (after each pass: increment @p i):
 *       @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_05}
 *       1. Set @p{queue->places[i].number} to @p{0U}.
 *    2. Set @p{queue->count} to @p{0U}.
 *       @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_05}
 *    3. Set @p{queue->is_created} to true.
 *       @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01}
 *    4. Set @p{queue->mode} to @p{__libc_file_mode(mode)}.
 *       @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01}
 *    5. Set @p{queue->max_size} to @p max_size.
 *       @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02},
 *       @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_03}
 *    6. Set @p{queue->max_count} to @p{(uint32_t) max_count}.
 *       @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_02},
 *       @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_03}
 * 7. Return @p error. @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_CREATE_QUEUE_04}
 *
 * @calls
 * - `__libc_file_mode()`
 */
static int create_queue(__libc_queue_t *queue, mode_t mode,
                        const struct mq_attr *attr)
{
    size_t max_size = queue->size_limit;
    size_t max_count = queue->count_limit;
    int error = 0;

    if (attr != NULL) {
        max_size = (size_t) attr->mq_msgsize;
        max_count = (size_t) attr->mq_maxmsg;
    }
    if ((queue->descriptors > 0U) || (max_size > queue->size_limit) ||
        (max_count > queue->count_limit)) {
        error = ENOSPC;
    } else {
        // A removed queue may have left messages.
        for (uint32_t i = 0U; i < queue->count_limit; i++) {
            queue->places[i].number = 0U;
        }
        queue->count = 0U;
        queue->is_created = true;
        queue->mode = __libc_file_mode(mode);
        queue->max_size = max_size;
        queue->max_count = (uint32_t) max_count;
    }

    return error;
}

/**
 * @funcname open_queue
 *
 * @description
 * Checks whether a message queue can be opened, and creates it first if it
 * doesn't exist and the caller wants that. Who creates it may do everything
 * with it, whatever its permissions are. Called in the critical section of the
 * threads.
 *
 * @params
 * @table
 * @row{queue, __libc_queue_t *, [in,out] The message queue, or NULL if the
 *   configuration doesn't have its name.}
 * @row{flags, unsigned int, [in] The flags of mq_open(), with the access mode.}
 * @row{mode, mode_t, [in] The permissions of a new message queue.}
 * @row{attr, const struct mq_attr *, [in] The attributes of a new message
 *   queue, or NULL.}
 * @endtable
 *
 * @return 0; EACCES if the configuration doesn't have the name of the message
 *         queue that is to be created, or if its permissions forbid the access;
 *         ENOENT if it doesn't exist and isn't to be created; EEXIST if it
 *         exists and must not; ENOSPC if there isn't enough memory for it, or
 *         if a removed queue with its name still uses this memory.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{may_create, const bool, Whether a message queue that doesn't exist is
 *   created}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_01}: If @p flags contains @p{O_CREAT}
 *   and the configuration has the message queue, which does not exist,
 *   @p open_queue() shall create it with @p mode and @p attr and return 0, if
 *   the configuration has enough memory for it, which no removed queue uses.
 *   @traced_from{SRQ_LIBC_MQ_002, SRQ_LIBC_MQ_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_03}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_02}: If the message queue exists, its
 *   permissions allow the access mode in @p flags, and @p flags does not
 *   contain both @p{O_CREAT} and @p{O_EXCL}, @p open_queue() shall leave it as
 *   it is and return 0.
 *   @traced_from{SRQ_LIBC_MQ_002, SRQ_LIBC_MQ_005, SRQ_LIBC_MQ_006}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_06}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_03}: If @p flags contains @p{O_CREAT}
 *   and the configuration does not have the message queue, @p open_queue()
 *   shall return @p{EACCES}.
 *   @traced_from{SRQ_LIBC_MQ_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_01}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_04}: If @p flags does not contain
 *   @p{O_CREAT} and the message queue does not exist, @p open_queue() shall
 *   return @p{ENOENT}.
 *   @traced_from{SRQ_LIBC_MQ_002}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_02}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_05}: If @p flags contains @p{O_CREAT}
 *   and @p{O_EXCL} and the message queue exists, @p open_queue() shall return
 *   @p{EEXIST}.
 *   @traced_from{SRQ_LIBC_MQ_002}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_04}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_06}: If the message queue exists,
 *   @p flags does not contain both @p{O_CREAT} and @p{O_EXCL}, and the
 *   permissions of the queue do not allow the access mode in @p flags,
 *   @p open_queue() shall return @p{EACCES}.
 *   @traced_from{SRQ_LIBC_MQ_006}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_05}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_07}: If @p flags contains @p{O_CREAT}
 *   and the configuration has the message queue, which does not exist, but not
 *   enough memory for what @p attr asks for, @p open_queue() shall return
 *   @p{ENOSPC}, and the queue still does not exist.
 *   @traced_from{SRQ_LIBC_MQ_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_03}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_08}: If @p flags contains @p{O_CREAT}
 *   and a removed message queue with this name is still open, and no new one
 *   exists, @p open_queue() shall return @p{ENOSPC}.
 *   @traced_from{SRQ_LIBC_MQ_030}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_03}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_01}: If @p queue is NULL and @p flags
 *   contains @p{O_CREAT}, @p open_queue() shall return @p{EACCES}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_03}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_02}: If @p flags does not contain
 *   @p{O_CREAT}, and @p queue is NULL or its @p is_created is false,
 *   @p open_queue() shall return @p{ENOENT}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_04}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_03}: If @p queue is not NULL, its
 *   @p is_created is false and @p flags contains @p{O_CREAT}, @p open_queue()
 *   shall call @p create_queue() once with @p{queue}, @p mode and @p attr, and
 *   return the result.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_01,
 *     HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_07, HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_08}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_04}: If @p is_created of @p queue is
 *   true, and @p flags contains @p{O_CREAT} and @p{O_EXCL}, @p open_queue()
 *   shall return @p{EEXIST}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_05}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_05}: If @p is_created of @p queue is
 *   true, @p flags does not contain both flags, and @p is_permitted() returns
 *   false for its @p mode and the bits @p{O_ACCMODE} of @p flags,
 *   @p open_queue() shall return @p{EACCES}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_06}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_06}: If @p is_created of @p queue is
 *   true, @p flags does not contain both flags, and @p is_permitted() returns
 *   true for these arguments, @p open_queue() shall return 0 and leave @p queue
 *   as it is.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_02}
 *
 * @design
 * 1. Set @p may_create to @p{(flags & (unsigned int) O_CREAT) != 0U}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_02},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_04}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_06}
 * 3. If @p queue is NULL and @p may_create is true:
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_01}
 *    1. Set @p error to @p{EACCES}.
 * 4. Otherwise, if @p queue is NULL, or @p{queue->is_created} and @p may_create
 *    are false: @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_02}
 *    1. Set @p error to @p{ENOENT}.
 * 5. Otherwise, if @p{queue->is_created} is false:
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_03}
 *    1. Call @p create_queue() with the arguments @p{queue}, @p mode and
 *       @p attr, and store the result in @p error.
 * 6. Otherwise, if @p may_create is true and @p{flags & (unsigned int) O_EXCL}
 *    is not equal to @p{0U}: @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_04}
 *    1. Set @p error to @p{EEXIST}.
 * 7. Otherwise, if
 *    @p{is_permitted(queue->mode, flags & (unsigned int) O_ACCMODE)} is false:
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_05}
 *    1. Set @p error to @p{EACCES}.
 * 8. Return @p error. @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_02},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_03},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_04},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_05},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_OPEN_QUEUE_06}
 *
 * @calls
 * - create_queue()
 * - is_permitted()
 */
static int open_queue(__libc_queue_t *queue, unsigned int flags, mode_t mode,
                      const struct mq_attr *attr)
{
    const bool may_create = (flags & (unsigned int) O_CREAT) != 0U;
    int error = 0;

    if ((queue == NULL) && may_create) {
        error = EACCES;
    } else if ((queue == NULL) || (!queue->is_created && !may_create)) {
        error = ENOENT;
    } else if (!queue->is_created) {
        error = create_queue(queue, mode, attr);
    } else if (may_create && ((flags & (unsigned int) O_EXCL) != 0U)) {
        error = EEXIST;
    } else if (!is_permitted(queue->mode, flags & (unsigned int) O_ACCMODE)) {
        error = EACCES;
    } else {
        // It is used as it is.
    }

    return error;
}

/**
 * @funcname mq_open
 *
 * @description
 * Opens a message queue, and creates it first if it doesn't exist and the
 * caller wants that (POSIX.1-2024). The names are those of the configuration of
 * the partition, which no other partition shares.
 *
 * Each call returns another descriptor, with an access mode and a flag
 * O_NONBLOCK of its own. It is one of the descriptors of the partition, as
 * those of sockets and shared memory objects.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name of the message queue.}
 * @row{oflag, int, [in] The access mode: @p{O_RDONLY} to receive, @p{O_WRONLY}
 *   to send, @p{O_RDWR} for both. @p{O_CREAT} with it: the queue is created if
 *   it doesn't exist. @p{O_EXCL} with this: it must not exist. @p{O_NONBLOCK}:
 *   the functions don't wait.}
 * @row{..., ..., [in] With @p{O_CREAT}: the permissions, a mode_t, and the
 *   attributes, a pointer to a struct mq_attr. NULL: those of the
 *   configuration.}
 * @endtable
 *
 * @return The descriptor; -1 if there is an error, with its number in errno:
 *         EINVAL if there is no such access mode, or if a number in the
 *         attributes isn't greater than 0; EMFILE if the partition has no
 *         descriptor left; EACCES if the configuration doesn't have the name of
 *         the queue that is to be created, or if its permissions forbid the
 *         access; ENOENT if it doesn't exist and isn't to be created; EEXIST if
 *         it exists and must not; ENOSPC if the configuration doesn't have
 *         enough memory for these attributes, or if a queue with this name that
 *         mq_unlink() has removed is still open.
 *
 * @globals
 * @table
 * @row{uses, __libc_queue_use_t[], What the descriptors of message queues are
 *   for}
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{access_mode, const unsigned int, The access mode}
 * @row{args, va_list, The variable arguments}
 * @row{attr, const struct mq_attr *, The attributes}
 * @row{descriptor, const __libc_descriptor_t, What the descriptor refers to}
 * @row{error, int, The number of the error, or 0}
 * @row{flags, const unsigned int, The flags}
 * @row{mode, mode_t, The permissions}
 * @row{mqdes, mqd_t, The descriptor}
 * @row{queue, __libc_queue_t *, What libc keeps for the message queue}
 * @row{use, const __libc_queue_use_t, What the descriptor is for}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_01}: If @p oflag contains @p{O_CREAT}, the
 *   attributes are NULL or both numbers in them are greater than 0 and not
 *   greater than those of the configuration, and the configuration lists the
 *   message queue @p name, which does not exist and of which no removed one is
 *   open, @p mq_open() shall create it with the permissions and the attributes,
 *   without messages, and return a descriptor of it.
 *   @traced_from{SRQ_LIBC_MQ_002, SRQ_LIBC_MQ_003, SRQ_LIBC_MQ_005,
 *     SRQ_LIBC_MQ_006}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_01, LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04,
 *     LLRQ_LIBC_MQ_OPEN_MQ_OPEN_05, LLRQ_LIBC_MQ_OPEN_MQ_OPEN_08}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_02}: If the message queue @p name exists,
 *   its permissions allow the access mode, and @p oflag does not contain both
 *   @p{O_CREAT} and @p{O_EXCL}, nor @p{O_CREAT} with a number in the attributes
 *   that is not greater than 0, @p mq_open() shall leave the queue as it is and
 *   return a descriptor of it.
 *   @traced_from{SRQ_LIBC_MQ_002, SRQ_LIBC_MQ_005, SRQ_LIBC_MQ_006}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04, LLRQ_LIBC_MQ_OPEN_MQ_OPEN_05,
 *     LLRQ_LIBC_MQ_OPEN_MQ_OPEN_08}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_03}: The descriptor that @p mq_open()
 *   returns shall be the lowest number that is no descriptor of the partition
 *   yet, with the access mode and the flag @p{O_NONBLOCK} of @p{oflag}.
 *   @traced_from{SRQ_LIBC_MQ_007}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_05}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_04}: If @p oflag contains no access mode,
 *   @p mq_open() shall return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_007, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_02}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_05}: If @p oflag contains @p{O_CREAT} and
 *   an access mode, and the attributes are not NULL and the number or the
 *   length of the messages in them is not greater than 0, @p mq_open() shall
 *   return -1 and store @p{EINVAL} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_005, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_03}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_06}: If the partition has no descriptor
 *   left, @p mq_open() shall return -1 and store @p{EMFILE} in @p{errno}, and
 *   no message queue is created.
 *   @traced_from{SRQ_LIBC_MQ_007, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_06}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}: If @p oflag contains @p{O_CREAT} and
 *   the configuration of the partition does not list the message queue @p name,
 *   @p mq_open() shall return -1 and store @p{EACCES} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04, LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_08}: If the message queue @p name exists,
 *   and its permissions do not allow the access mode, @p mq_open() shall return
 *   -1 and store @p{EACCES} in @p{errno}, unless @p oflag contains @p{O_CREAT}
 *   and @p{O_EXCL}.
 *   @traced_from{SRQ_LIBC_MQ_006, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04, LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_09}: If @p oflag does not contain
 *   @p{O_CREAT} and the message queue @p name does not exist, @p mq_open()
 *   shall return -1 and store @p{ENOENT} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04, LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_10}: If @p oflag contains @p{O_CREAT} and
 *   @p{O_EXCL} and the message queue @p name exists, @p mq_open() shall return
 *   -1 and store @p{EEXIST} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_002, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04, LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_11}: If @p oflag contains @p{O_CREAT}, the
 *   message queue @p name does not exist, and the attributes ask for more or
 *   longer messages than the configuration says, @p mq_open() shall return -1
 *   and store @p{ENOSPC} in @p{errno}, and the queue still does not exist.
 *   @traced_from{SRQ_LIBC_MQ_003, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04, LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_12}: If @p oflag contains @p{O_CREAT}, and
 *   a message queue @p name that @p mq_unlink() has removed is still open,
 *   @p mq_open() shall return -1 and store @p{ENOSPC} in @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_030, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04, LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_01}: If and only if @p oflag contains
 *   @p{O_CREAT}, @p mq_open() shall read two variable arguments, a @p{mode_t}
 *   and a pointer to a @p{struct mq_attr}, the permissions and the attributes;
 *   without it, they are 0 and NULL.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_01}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_02}: If both bits of @p{O_ACCMODE} are set
 *   in @p{oflag}, @p mq_open() shall store @p{EINVAL} in @p errno and return
 *   -1.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_04}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_03}: If the attributes are not NULL, and
 *   their @p mq_maxmsg or @p mq_msgsize is not greater than 0, @p mq_open()
 *   shall store @p{EINVAL} in @p errno and return -1.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_05}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04}: If neither of this is the case and
 *   @p{__libc_descriptor_find()} returns a number that is not negative,
 *   @p mq_open() shall call @p open_queue() once with the result of
 *   @p find_name() for @p{name}, @p{oflag}, the permissions and the attributes.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_01, HLRQ_LIBC_MQ_OPEN_MQ_OPEN_02,
 *     HLRQ_LIBC_MQ_OPEN_MQ_OPEN_07, HLRQ_LIBC_MQ_OPEN_MQ_OPEN_08,
 *     HLRQ_LIBC_MQ_OPEN_MQ_OPEN_09, HLRQ_LIBC_MQ_OPEN_MQ_OPEN_10,
 *     HLRQ_LIBC_MQ_OPEN_MQ_OPEN_11, HLRQ_LIBC_MQ_OPEN_MQ_OPEN_12}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_05}: If @p open_queue() returns 0,
 *   @p mq_open() shall store in the element of @p uses with this number the
 *   queue, whether @p oflag has not the access mode @p{O_WRONLY}
 *   (@p{may_receive}), nor @p{O_RDONLY} (@p{may_send}), and whether it contains
 *   @p{O_NONBLOCK}, increment @p descriptors of the queue, call
 *   @p{__libc_descriptor_set()} once for the number with the type
 *   @p{DESCRIPTOR_QUEUE}, and return the number.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_01, HLRQ_LIBC_MQ_OPEN_MQ_OPEN_02,
 *     HLRQ_LIBC_MQ_OPEN_MQ_OPEN_03}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_06}: If @p{__libc_descriptor_find()}
 *   returns a negative number, @p mq_open() shall store @p{EMFILE} in @p errno
 *   and return -1 without calling @p{open_queue()}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_06}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}: If @p open_queue() returns another
 *   number than 0, @p mq_open() shall store it in @p errno and return -1, and
 *   no descriptor is used.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_07, HLRQ_LIBC_MQ_OPEN_MQ_OPEN_08,
 *     HLRQ_LIBC_MQ_OPEN_MQ_OPEN_09, HLRQ_LIBC_MQ_OPEN_MQ_OPEN_10,
 *     HLRQ_LIBC_MQ_OPEN_MQ_OPEN_11, HLRQ_LIBC_MQ_OPEN_MQ_OPEN_12}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_08}: @p mq_open() shall do all this with
 *   the queue and the descriptors between one call of @p msection_enter() and
 *   one of @p msection_leave() with @p{__libc_thread_section}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_OPEN_01, HLRQ_LIBC_MQ_OPEN_MQ_OPEN_02}
 *
 * @design
 * 1. Set @p flags to @p{(unsigned int) oflag}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_02},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04}
 * 2. Set @p access_mode to @p{flags & (unsigned int) O_ACCMODE}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_02},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_05}
 * 3. Set @p attr to NULL. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_01}
 * 4. Set @p mode to @p{0U}. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_01}
 * 5. Set @p mqdes to @p{-1}. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_02},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_03}
 * 6. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_05}
 * 7. If @p{flags & (unsigned int) O_CREAT} is not equal to @p{0U}:
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_01}
 *    1. Start @p args after @p oflag with @p{va_start}.
 *    2. Set @p mode to the next argument, a @p{mode_t}, with @p{va_arg}.
 *    3. Set @p attr to the next argument, a @p{struct mq_attr *}, with
 *       @p{va_arg}.
 *    4. End @p args with @p{va_end}.
 * 8. If @p access_mode is equal to @p{O_ACCMODE}:
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_02}
 *    1. Set @p error to @p{EINVAL}.
 * 9. Otherwise, if @p attr is not NULL, and @p{attr->mq_maxmsg} or
 *    @p{attr->mq_msgsize} is not greater than @p{0}:
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_03}
 *    1. Set @p error to @p{EINVAL}.
 * 10. Otherwise: @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_05},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_06},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_08}
 *     1. Set @p queue to @p{find_name(name)}.
 *        @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04}
 *     2. Call @p msection_enter() with the address of
 *        @p{__libc_thread_section}. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_08}
 *     3. Set @p mqdes to @p{__libc_descriptor_find()}.
 *        @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04},
 *        @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_06}
 *     4. If @p mqdes is less than @p{0}: @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_06}
 *        1. Set @p error to @p{EMFILE}.
 *     5. Otherwise: @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_04},
 *        @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}
 *        1. Call @p open_queue() with the arguments @p{queue}, @p{flags},
 *           @p mode and @p attr, and store the result in @p error.
 *     6. If @p error is equal to @p{0}: @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_05}
 *        1. Set @p{use.queue} to @p queue.
 *        2. Set @p{use.may_receive} to whether @p access_mode is not equal to
 *           @p{O_WRONLY}.
 *        3. Set @p{use.may_send} to whether @p access_mode is not equal to
 *           @p{O_RDONLY}.
 *        4. Set @p{use.is_nonblocking} to
 *           @p{(flags & (unsigned int) O_NONBLOCK) != 0U}.
 *        5. Set @p{descriptor.type} to @p{DESCRIPTOR_QUEUE}.
 *        6. Set @p{descriptor.may_write} to @p{use.may_send}.
 *        7. Set @p{descriptor.object} to @p{0U}.
 *        8. Set @p{uses[mqdes]} to @p use.
 *        9. Increment @p{queue->descriptors}.
 *        10. Call @p{__libc_descriptor_set()} with the arguments @p mqdes and
 *            @p descriptor.
 *     7. Call @p msection_leave() with the address of
 *        @p{__libc_thread_section}. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_08}
 * 11. If @p error is not equal to @p{0}: @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_02},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_03},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_06},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}
 *     1. Set @p mqdes to @p{__libc_result(error)}.
 * 12. Return @p mqdes. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_02},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_03},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_05},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_06},
 *     @llrref{LLRQ_LIBC_MQ_OPEN_MQ_OPEN_07}
 *
 * @calls
 * - find_name()
 * - msection_enter()
 * - `__libc_descriptor_find()`
 * - open_queue()
 * - `__libc_descriptor_set()`
 * - msection_leave()
 * - `__libc_result()`
 */
mqd_t mq_open(const char *name, int oflag, ...)
{
    const unsigned int flags = (unsigned int) oflag;
    const unsigned int access_mode = flags & (unsigned int) O_ACCMODE;
    const struct mq_attr *attr = NULL;
    mode_t mode = 0U;
    mqd_t mqdes = -1;
    int error = 0;

    if ((flags & (unsigned int) O_CREAT) != 0U) {
        va_list args;

        va_start(args, oflag);
        mode = va_arg(args, mode_t);
        attr = va_arg(args, struct mq_attr *);
        va_end(args);
    }
    if (access_mode == (unsigned int) O_ACCMODE) {
        error = EINVAL;
    } else if ((attr != NULL) &&
               ((attr->mq_maxmsg <= 0) || (attr->mq_msgsize <= 0))) {
        error = EINVAL;
    } else {
        __libc_queue_t *queue = find_name(name);

        msection_enter(&__libc_thread_section);
        mqdes = __libc_descriptor_find();
        if (mqdes < 0) {
            error = EMFILE;
        } else {
            error = open_queue(queue, flags, mode, attr);
        }
        if (error == 0) {
            const __libc_queue_use_t use = {
                .queue = queue,
                .may_receive = access_mode != (unsigned int) O_WRONLY,
                .may_send = access_mode != (unsigned int) O_RDONLY,
                .is_nonblocking = (flags & (unsigned int) O_NONBLOCK) != 0U
            };
            const __libc_descriptor_t descriptor = {
                .type = DESCRIPTOR_QUEUE,
                .may_write = use.may_send,
                .object = 0U
            };

            uses[mqdes] = use;
            queue->descriptors++;
            __libc_descriptor_set(mqdes, descriptor);
        }
        msection_leave(&__libc_thread_section);
    }
    if (error != 0) {
        mqdes = __libc_result(error);
    }

    return mqdes;
}

/**
 * @funcname end_waits
 *
 * @description
 * Ends the waits of the threads that wait at a message queue with a descriptor
 * that is being closed. Called in the critical section of the threads, so they
 * go on when the calling thread has left it.
 *
 * @params
 * @table
 * @row{waiting, unsigned int *, [in,out] How many threads wait for the same:
 *   @p receivers or @p senders of the queue.}
 * @row{mqdes, mqd_t, [in] The descriptor.}
 * @endtable
 *
 * @globals
 * @table
 * @row{kshd, jet_kernel_shared_t, The data that the kernel shares with the
 *   partition}
 * @row{posix_config_threads, __libc_thread_t[], What libc keeps for each
 *   thread}
 * @endtable
 *
 * @locals
 * @table
 * @row{i, uint32_t, The ID of a thread}
 * @row{thread, const __libc_thread_t *, What libc keeps for this thread}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_END_WAITS_01}: @p end_waits() shall end the waits
 *   for the object of @p waiting of all threads that have begun them with the
 *   descriptor @p{mqdes}, so that their functions fail with @p{EBADF}.
 *   @traced_from{SRQ_LIBC_MQ_028}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_END_WAITS_01}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_END_WAITS_02}: @p end_waits() shall let all other
 *   threads go on waiting.
 *   @traced_from{SRQ_LIBC_MQ_028}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_END_WAITS_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_OPEN_END_WAITS_01}: For each element of
 *   @p{posix_config_threads} from 1 to @p max_n_threads of @p kshd minus 1
 *   whose @p waits_for is equal to @p{waiting}, and whose @p message has the
 *   @p descriptor @p{mqdes}, @p end_waits() shall set @p error of this message
 *   to @p{EBADF} and call @p{__libc_wake()} once with @p waiting and the index
 *   of the element.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_END_WAITS_01}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_END_WAITS_02}: If @p waits_for of an element is
 *   not equal to @p{waiting}, or its @p message has another @p{descriptor},
 *   @p end_waits() shall leave it as it is.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_END_WAITS_02}
 *
 * @design
 * 1. Set @p i to @p{1U}; then while @p i is less than @p{kshd.max_n_threads},
 *    repeat (after each pass: increment @p i):
 *    @llrref{LLRQ_LIBC_MQ_OPEN_END_WAITS_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_END_WAITS_02}
 *    1. Set @p thread to the address of @p{posix_config_threads[i]}.
 *    2. If @p{thread->waits_for} is equal to @p waiting, and
 *       @p{thread->message->descriptor} is equal to @p{mqdes}:
 *       @llrref{LLRQ_LIBC_MQ_OPEN_END_WAITS_01}
 *       1. Set @p{thread->message->error} to @p{EBADF}.
 *       2. Call @p{__libc_wake()} with the arguments @p waiting and @p{i}, and
 *          discard the result.
 *
 * @calls
 * - `__libc_wake()`
 */
static void end_waits(unsigned int *waiting, mqd_t mqdes)
{
    for (uint32_t i = 1U; i < kshd.max_n_threads; i++) {
        const __libc_thread_t *thread = &posix_config_threads[i];

        if ((thread->waits_for == waiting) &&
            (thread->message->descriptor == mqdes)) {
            thread->message->error = EBADF;
            // If its time limit has just ended the wait, it reports this.
            (void) __libc_wake(waiting, i);
        }
    }
}

/**
 * @funcname mq_close
 *
 * @description
 * Closes a descriptor of a message queue (POSIX.1-2024). The queue keeps its
 * messages, also if it has no other descriptor, unless mq_unlink() has removed
 * it: then this frees its memory.
 *
 * The standard leaves open what happens to a thread that waits at the queue
 * with this descriptor. Here, its wait ends with EBADF, as that of a thread
 * that waits for a socket when this is closed.
 *
 * @params
 * @table
 * @row{mqdes, mqd_t, [in] The descriptor.}
 * @endtable
 *
 * @return 0; -1 with EBADF in errno if this isn't a descriptor of a message
 *         queue.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{nothing, const __libc_descriptor_t, A descriptor that refers to nothing}
 * @row{queue, __libc_queue_t *, The message queue}
 * @row{use, const __libc_queue_use_t *, What the descriptor is for}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}: If @p mqdes is a descriptor of a
 *   message queue, @p mq_close() shall close it, so that it is no descriptor
 *   any more until a function that opens something returns it again, and return
 *   0.
 *   @traced_from{SRQ_LIBC_MQ_026}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_02}: If @p mqdes is not a descriptor of a
 *   message queue, @p mq_close() shall return -1 and store @p{EBADF} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_026, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_02}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_03}: If the partition has been registered
 *   at the message queue with @p{mqdes}, and no message has come since,
 *   @p mq_close() shall end this, so that the partition can be registered there
 *   with another descriptor.
 *   @traced_from{SRQ_LIBC_MQ_027}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_03, LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_04}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_04}: If the partition has been registered
 *   at the message queue with another descriptor, @p mq_close() shall leave it
 *   registered.
 *   @traced_from{SRQ_LIBC_MQ_027}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_05}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_05}: If threads wait at the message queue
 *   with the descriptor @p{mqdes}, @p mq_close() shall end their waits.
 *   @traced_from{SRQ_LIBC_MQ_028}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_06}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_06}: If @p mq_unlink() has removed the
 *   message queue and @p mqdes is its last descriptor, @p mq_close() shall
 *   free its memory, so that @p mq_open() can create a new queue with its name.
 *   @traced_from{SRQ_LIBC_MQ_030}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}: If @p{__libc_queue_find()} returns a
 *   use for @p{mqdes}, @p mq_close() shall call @p{__libc_descriptor_set()}
 *   once for @p mqdes with a descriptor of the @p type @p{DESCRIPTOR_FREE},
 *   decrement @p descriptors of the queue, both in the critical section
 *   @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01, HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_06}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_02}: If @p{__libc_queue_find()} returns
 *   NULL for @p{mqdes}, @p mq_close() shall return the result of
 *   @p{__libc_result()} for @p{EBADF} and change nothing.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_02}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_03}: If @p notice_descriptor of the queue
 *   is equal to @p{mqdes}, @p mq_close() shall set it to
 *   @p{QUEUE_NO_DESCRIPTOR}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_03}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_04}: If and only if @p notice_descriptor
 *   was equal to @p mqdes and @p notice of the queue is
 *   @p{QUEUE_NOTICE_WANTED}, @p mq_close() shall set @p notice to
 *   @p{QUEUE_NOTICE_NONE}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_03}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_05}: If @p notice_descriptor of the queue
 *   is not equal to @p{mqdes}, @p mq_close() shall leave it and @p notice as
 *   they are.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_04}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_06}: If @p{__libc_queue_find()} returns a
 *   use, @p mq_close() shall call @p end_waits() twice with @p{mqdes}, with the
 *   address of @p receivers of the queue and with that of @p{senders}.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_CLOSE_05}
 *
 * @design
 * 1. Set @p nothing to a descriptor with the @p type @p{DESCRIPTOR_FREE},
 *    @p may_write @p{false} and @p object @p{0U}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}
 * 4. Set @p use to @p{__libc_queue_find(mqdes)}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_02}
 * 5. If @p use is NULL: @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_02}
 *    1. Set @p error to @p{EBADF}.
 * 6. Otherwise: @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_03},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_04},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_05},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_06}
 *    1. Set @p queue to @p{use->queue}. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}
 *    2. Call @p{__libc_descriptor_set()} with the arguments @p mqdes and
 *       @p nothing. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}
 *    3. Decrement @p{queue->descriptors}.
 *       @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}
 *    4. If @p{queue->notice_descriptor} is equal to @p{mqdes}:
 *       @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_03},
 *       @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_04},
 *       @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_05}
 *       1. Set @p{queue->notice_descriptor} to @p{QUEUE_NO_DESCRIPTOR}.
 *          @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_03}
 *       2. If @p{queue->notice} is equal to @p{QUEUE_NOTICE_WANTED}:
 *          @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_04}
 *          1. Set @p{queue->notice} to @p{QUEUE_NOTICE_NONE}.
 *    5. Call @p end_waits() with the arguments the address of
 *       @p{queue->receivers} and @p{mqdes}.
 *       @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_06}
 *    6. Call @p end_waits() with the arguments the address of
 *       @p{queue->senders} and @p{mqdes}.
 *       @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_06}
 * 7. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01}
 * 8. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_CLOSE_02}
 *
 * @calls
 * - msection_enter()
 * - `__libc_queue_find()`
 * - `__libc_descriptor_set()`
 * - end_waits()
 * - msection_leave()
 * - `__libc_result()`
 */
int mq_close(mqd_t mqdes)
{
    const __libc_descriptor_t nothing = {
        .type = DESCRIPTOR_FREE, .may_write = false, .object = 0U
    };
    const __libc_queue_use_t *use;
    int error = 0;

    msection_enter(&__libc_thread_section);
    use = __libc_queue_find(mqdes);
    if (use == NULL) {
        error = EBADF;
    } else {
        __libc_queue_t *queue = use->queue;

        __libc_descriptor_set(mqdes, nothing);
        queue->descriptors--;
        if (queue->notice_descriptor == mqdes) {
            // So mq_notify() finds out if it is just registering the partition.
            queue->notice_descriptor = QUEUE_NO_DESCRIPTOR;
            if (queue->notice == QUEUE_NOTICE_WANTED) {
                queue->notice = QUEUE_NOTICE_NONE;
            }
        }
        end_waits(&queue->receivers, mqdes);
        end_waits(&queue->senders, mqdes);
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}

/**
 * @funcname mq_unlink
 *
 * @description
 * Removes a message queue (POSIX.1-2024). Those who have it open can go on
 * using it until they close it. mq_open() can create a new one with this name
 * then: there is memory for one message queue of each name.
 *
 * @params
 * @table
 * @row{name, const char *, [in] The name of the message queue.}
 * @endtable
 *
 * @return 0; -1 with ENOENT in errno if the message queue doesn't exist, also
 *         if the configuration doesn't have its name.
 *
 * @globals
 * @table
 * @row{__libc_thread_section, msection_t, The critical section of the threads
 *   and of what they wait for}
 * @endtable
 *
 * @locals
 * @table
 * @row{error, int, The number of the error, or 0}
 * @row{queue, __libc_queue_t *, What libc keeps for the message queue}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01}: If the message queue @p name
 *   exists, @p mq_unlink() shall remove it, so that @p mq_open() does not find
 *   it any more, and return 0.
 *   @traced_from{SRQ_LIBC_MQ_029}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_UNLINK_02}: If the message queue @p name is
 *   open, @p mq_unlink() shall leave its descriptors, its messages, the threads
 *   that wait there and the registration of the partition as they are.
 *   @traced_from{SRQ_LIBC_MQ_030}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01}
 * - @hlrid{HLRQ_LIBC_MQ_OPEN_MQ_UNLINK_03}: If the message queue @p name does
 *   not exist, @p mq_unlink() shall return -1 and store @p{ENOENT} in
 *   @p{errno}.
 *   @traced_from{SRQ_LIBC_MQ_029, SRQ_LIBC_ERRNO_003}
 *   @traces_to{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_02}
 *
 * @llr
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01}: If @p find_name() returns an
 *   element for @p name, and its @p is_created is true, @p mq_unlink() shall
 *   set @p is_created to false and change nothing else, in the critical section
 *   @p{__libc_thread_section}, and return 0.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01,
 *     HLRQ_LIBC_MQ_OPEN_MQ_UNLINK_02}
 * - @llrid{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_02}: If @p find_name() returns NULL for
 *   @p name, or an element whose @p is_created is false, @p mq_unlink() shall
 *   return the result of @p{__libc_result()} for @p{ENOENT} and change nothing.
 *   @traced_from{HLRQ_LIBC_MQ_OPEN_MQ_UNLINK_03}
 *
 * @design
 * 1. Set @p queue to @p{find_name(name)}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_02}
 * 2. Set @p error to @p 0. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01}
 * 3. Call @p msection_enter() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01}
 * 4. If @p queue is NULL or @p{queue->is_created} is false:
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_02}
 *    1. Set @p error to @p{ENOENT}.
 * 5. Otherwise: @llrref{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01}
 *    1. Set @p{queue->is_created} to false.
 * 6. Call @p msection_leave() with the address of @p{__libc_thread_section}.
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01}
 * 7. Return @p{__libc_result(error)}. @llrref{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_01},
 *    @llrref{LLRQ_LIBC_MQ_OPEN_MQ_UNLINK_02}
 *
 * @calls
 * - find_name()
 * - msection_enter()
 * - msection_leave()
 * - `__libc_result()`
 */
int mq_unlink(const char *name)
{
    __libc_queue_t *queue = find_name(name);
    int error = 0;

    msection_enter(&__libc_thread_section);
    if ((queue == NULL) || !queue->is_created) {
        error = ENOENT;
    } else {
        queue->is_created = false;
    }
    msection_leave(&__libc_thread_section);

    return __libc_result(error);
}
