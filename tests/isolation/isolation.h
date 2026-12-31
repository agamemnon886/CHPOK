/*
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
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
	What the partitions of the test share: the addresses that P1 attacks,
	the times of the schedule, and the I/O ports of P3.
*/

#ifndef ISOLATION_H
#define ISOLATION_H

#include <stdint.h>

#define MS 1000000LL

// The sum of the slots that P2 doesn't have, as in config-<board>.xml.
#define OTHER_SLOTS (30 * MS)
// The major frame of the schedule.
#define FRAME (50 * MS)

// The size of the message of the port END, and how long it is valid.
#define END_SIZE 4
#define END_REFRESH 1000000000LL

/*
	Where the kernel sees things in the memory, on each board: a partition
	has other addresses, and nothing at these.

	  KERNEL_ADDRESS      the code of the kernel
	  RAM_ADDRESS         the memory of the partitions
	  DEVICE_ADDRESS      the registers of a device of the board: the local
	                      interrupt controller, or the serial port
	  OWN_ADDRESS         the memory of a partition, for this partition
*/
#if defined(__x86_64__)
#define KERNEL_ADDRESS 0x100000UL
#define RAM_ADDRESS 0x1200000UL
#define DEVICE_ADDRESS 0xfee00000UL
#define OWN_ADDRESS 0x40000000UL
#else
#define KERNEL_ADDRESS 0x40100000UL
#define RAM_ADDRESS 0x41200000UL
#define DEVICE_ADDRESS 0x09000000UL
#define OWN_ADDRESS 0x100000000UL
#endif

// A partition can have up to 1 GiB. This one has less than half of it.
#define BEHIND_OWN_MEMORY (OWN_ADDRESS + 0x20000000UL)

/*
	Two I/O ports of P3, of the printer port of a PC: that of its data, and
	that of its control lines. A partition can read what it has written
	there.
*/
#define DATA_PORT 0x378U
#define CONTROL_PORT 0x37aU
// The control lines that can be written.
#define CONTROL_LINES 0x0fU

#endif // ISOLATION_H
