/*
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros and types are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 */

#ifndef POK_VIRTIO_IDS_H
#define POK_VIRTIO_IDS_H
/*
 * Virtio IDs
 *
 * This header is BSD licensed so anyone can use the definitions to implement
 * compatible drivers/servers.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. Neither the name of IBM nor the names of its contributors
 *    may be used to endorse or promote products derived from this software
 *    without specific prior written permission.
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS ``AS IS'' AND
 * ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED.  IN NO EVENT SHALL IBM OR CONTRIBUTORS BE LIABLE
 * FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL
 * DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS
 * OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION)
 * HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY
 * OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF
 * SUCH DAMAGE.
 *
 * Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: the header guard
 * isn't a reserved identifier.
 */

/**
 * @name Virtio device IDs
 * The PCI subsystem device IDs of the virtio devices.
 * @{
 */

/**
 * @macroname VIRTIO_ID_NET
 *
 * @description
 * Virtio net.
 */
#define VIRTIO_ID_NET		1

/**
 * @macroname VIRTIO_ID_BLOCK
 *
 * @description
 * Virtio block.
 */
#define VIRTIO_ID_BLOCK		2

/**
 * @macroname VIRTIO_ID_CONSOLE
 *
 * @description
 * Virtio console.
 */
#define VIRTIO_ID_CONSOLE	3

/**
 * @macroname VIRTIO_ID_RNG
 *
 * @description
 * Virtio rng.
 */
#define VIRTIO_ID_RNG		4

/**
 * @macroname VIRTIO_ID_BALLOON
 *
 * @description
 * Virtio balloon.
 */
#define VIRTIO_ID_BALLOON	5

/**
 * @macroname VIRTIO_ID_RPMSG
 *
 * @description
 * Virtio remote processor messaging.
 */
#define VIRTIO_ID_RPMSG		7

/**
 * @macroname VIRTIO_ID_SCSI
 *
 * @description
 * Virtio scsi.
 */
#define VIRTIO_ID_SCSI		8

/**
 * @macroname VIRTIO_ID_9P
 *
 * @description
 * 9p virtio console.
 */
#define VIRTIO_ID_9P		9

/**
 * @macroname VIRTIO_ID_RPROC_SERIAL
 *
 * @description
 * Virtio remoteproc serial link.
 */
#define VIRTIO_ID_RPROC_SERIAL 11

/**
 * @macroname VIRTIO_ID_CAIF
 *
 * @description
 * Virtio caif.
 */
#define VIRTIO_ID_CAIF	       12

/** @} */


#endif /* POK_VIRTIO_IDS_H */
