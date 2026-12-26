/*
 *                               POK header
 * 
 * The following file is a part of the POK project. Any modification should
 * made according to the POK licence. You CANNOT use this file or a part of
 * this file is this part of a file for your own project
 *
 * For more information on the POK licence, please see our LICENCE FILE
 *
 * Please follow the coding guidelines described in doc/CODING_GUIDELINES
 *
 *                                      Copyright (c) 2007-2009 POK team 
 *
 * Created by julien on Thu Jan 15 23:34:13 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: ported from
 * boards/x86-qemu/pic.c to x86_64 (64-bit).
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: braces around
 * all if/else/loop bodies; U suffixes for unsigned constants;
 * pok_pic_init() returns void (it always succeeded); the new masks are
 * computed as uint8_t.
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the
 * file and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-11-15: moved from
 * boards/x86_64-qemu/pic.c (the board support packages are in kernel/bsps);
 * the function headers follow outb() and inb(), which call x86_outb() and
 * x86_inb().
 * Modified by Kirill Brazhnikov, 2026-11-16: high and low level requirements of
 * the functions, traced to the system requirements (docs/SRQs), and the steps
 * of their design linked to the LLRs.
 * Modified by Kirill Brazhnikov, 2026-11-17: the high level requirements
 * trace to the system requirements split into requirements of one "shall"
 * each.
 * Modified by Kirill Brazhnikov, 2026-11-19: the requirements name their
 * parents after Traced From: (it was Traces to:), and each HLR lists its LLRs
 * after Traces To:; the identifiers of the HLRs and LLRs start with HLRQ_ and
 * LLRQ_.
 * Modified by Kirill Brazhnikov, 2026-12-02: each high level requirement
 * states one outcome that a caller sees, with every value that the function
 * returns and every error that it reports for it (yes and no answers have one
 * each); the outcomes that had no HLR have one now.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-07: it includes <uapi/jetos_errno.h>
 * (the POK_ERRNO_* codes) instead of <errno.h>, which is removed: the only
 * errno.h of JetOS is the <errno.h> of libpok's C library.
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h) instead of <uapi/jetos_errno.h>, which is removed:
 * the results of the kernel's services are EOK and the error numbers of POSIX
 * (<errno.h>) instead of the POK_ERRNO_* codes, and their type is int32_t
 * instead of pok_ret_e.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * The 8259 programmable interrupt controllers (master and slave) of the
 * x86_64 QEMU board.
 */


#include <types.h>
#include <errno.h>

#include <ioports.h>

#include "pic.h"

/**
 * @funcname pok_pic_init
 *
 * @description
 * Initializes the master and slave 8259 interrupt controllers: IRQs 0-7 are
 * delivered as vectors 0x20-0x27 and IRQs 8-15 as 0x28-0x2f, the slave is
 * cascaded on IRQ 2, and every IRQ except the cascade is masked. Called once
 * by ja_bsp_init().
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PIC_POK_PIC_INIT_01}: @p pok_pic_init() shall initialize the
 *   two 8259 interrupt controllers so that IRQs 0 to 7 come as vectors 32 to 39
 *   and 8 to 15 as 40 to 47, the slave cascaded on IRQ 2, with every IRQ masked
 *   but the cascade.
 *   @traced_from{SRQ_JET_BSP_002, SRQ_JET_INT_001, SRQ_JET_INT_006}
 *   @traces_to{LLRQ_PIC_POK_PIC_INIT_01}
 *
 * @llr
 * - @llrid{LLRQ_PIC_POK_PIC_INIT_01}: @p pok_pic_init() shall write with
 *   @p outb(), in this order, @p{PIC_MASTER_ICW1} to @p{PIC_MASTER_BASE},
 *   @p{PIC_SLAVE_ICW1} to @p{PIC_SLAVE_BASE}, then @p{PIC_MASTER_ICW2} to
 *   @p{PIC_MASTER_BASE + 1}, @p{PIC_SLAVE_ICW2} to @p{PIC_SLAVE_BASE + 1},
 *   @p{PIC_MASTER_ICW3} to @p{PIC_MASTER_BASE + 1}, @p{PIC_SLAVE_ICW3} to
 *   @p{PIC_SLAVE_BASE + 1}, @p{PIC_MASTER_ICW4} to @p{PIC_MASTER_BASE + 1},
 *   @p{PIC_SLAVE_ICW4} to @p{PIC_SLAVE_BASE + 1}, and then the masks @p{0xfb}
 *   to @p{PIC_MASTER_BASE + 1} and @p{0xff} to @p{PIC_SLAVE_BASE + 1}.
 *   @traced_from{HLRQ_PIC_POK_PIC_INIT_01}
 *
 * @design
 * 1. Use the macro @p{outb (PIC_MASTER_BASE, PIC_MASTER_ICW1)}.
 *    @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 * 2. Use the macro @p{outb (PIC_SLAVE_BASE, PIC_SLAVE_ICW1)}.
 *    @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 * 3. Use the macro @p{outb (PIC_MASTER_BASE + 1, PIC_MASTER_ICW2)}.
 *    @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 * 4. Use the macro @p{outb (PIC_SLAVE_BASE + 1, PIC_SLAVE_ICW2)}.
 *    @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 * 5. Use the macro @p{outb (PIC_MASTER_BASE + 1, PIC_MASTER_ICW3)}.
 *    @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 * 6. Use the macro @p{outb (PIC_SLAVE_BASE + 1, PIC_SLAVE_ICW3)}.
 *    @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 * 7. Use the macro @p{outb (PIC_MASTER_BASE + 1, PIC_MASTER_ICW4)}.
 *    @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 * 8. Use the macro @p{outb (PIC_SLAVE_BASE + 1, PIC_SLAVE_ICW4)}.
 *    @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 * 9. Use the macro @p{outb (PIC_MASTER_BASE + 1, 0xfb)}.
 *    @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 * 10. Use the macro @p{outb (PIC_SLAVE_BASE + 1, 0xff)}.
 *     @llrref{LLRQ_PIC_POK_PIC_INIT_01}
 *
 * @calls
 * - x86_outb()
 */
void pok_pic_init (void)
{
   outb (PIC_MASTER_BASE, PIC_MASTER_ICW1);
   outb (PIC_SLAVE_BASE, PIC_SLAVE_ICW1);

   outb (PIC_MASTER_BASE + 1, PIC_MASTER_ICW2);
   outb (PIC_SLAVE_BASE + 1, PIC_SLAVE_ICW2);

   outb (PIC_MASTER_BASE + 1, PIC_MASTER_ICW3);
   outb (PIC_SLAVE_BASE + 1, PIC_SLAVE_ICW3);

   outb (PIC_MASTER_BASE + 1, PIC_MASTER_ICW4);
   outb (PIC_SLAVE_BASE + 1, PIC_SLAVE_ICW4);

   /* Mask everything */
   outb (PIC_MASTER_BASE + 1, 0xfb);
   outb (PIC_SLAVE_BASE + 1, 0xff);
}

/**
 * @funcname pok_pic_mask
 *
 * @description
 * Masks (disables) one IRQ line of the interrupt controllers.
 *
 * @params
 * @table
 * @row{irq, uint8_t, [in] The IRQ line, 0-15.}
 * @endtable
 *
 * @return EOK, or EINVAL if irq is above 15.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mask, uint8_t, The interrupt mask read from the controller}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIC_POK_PIC_MASK_01}: If @p irq is from 0 to 15,
 *   @p pok_pic_mask() shall mask that IRQ line of the interrupt controllers and
 *   return @p{EOK}.
 *   @traced_from{SRQ_JET_INT_006}
 *   @traces_to{LLRQ_PIC_POK_PIC_MASK_02, LLRQ_PIC_POK_PIC_MASK_03}
 * - @hlrid{HLRQ_PIC_POK_PIC_MASK_02}: If @p irq is greater than 15,
 *   @p pok_pic_mask() shall return @p{EINVAL} without masking a line.
 *   @traced_from{SRQ_JET_INT_006}
 *   @traces_to{LLRQ_PIC_POK_PIC_MASK_01}
 *
 * @llr
 * - @llrid{LLRQ_PIC_POK_PIC_MASK_01}: If @p irq is greater than 15,
 *   @p pok_pic_mask() shall return @p{EINVAL} without reading or
 *   writing a port.
 *   @traced_from{HLRQ_PIC_POK_PIC_MASK_02}
 * - @llrid{LLRQ_PIC_POK_PIC_MASK_02}: If @p irq is less than 8,
 *   @p pok_pic_mask() shall read the byte at @p{PIC_MASTER_BASE + 1} with
 *   @p inb(), write it back with @p outb() with its bit @p irq set, and return
 *   @p{EOK}.
 *   @traced_from{HLRQ_PIC_POK_PIC_MASK_01}
 * - @llrid{LLRQ_PIC_POK_PIC_MASK_03}: If @p irq is from 8 to 15,
 *   @p pok_pic_mask() shall read the byte at @p{PIC_SLAVE_BASE + 1} with
 *   @p inb(), write it back with @p outb() with its bit @p irq minus 8 set, and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_PIC_POK_PIC_MASK_01}
 *
 * @design
 * 1. If @p irq is greater than @p{15U}: @llrref{LLRQ_PIC_POK_PIC_MASK_01}
 *    1. Return @p{(EINVAL)}.
 * 2. If @p irq is less than @p{8U}: @llrref{LLRQ_PIC_POK_PIC_MASK_02}
 *    1. Set @p mask to @p{inb (PIC_MASTER_BASE + 1)}.
 *    2. Use the macro
 *       @p{outb (PIC_MASTER_BASE + 1, (uint8_t) (mask | (1U << irq)))}.
 * 3. Otherwise: @llrref{LLRQ_PIC_POK_PIC_MASK_03}
 *    1. Set @p mask to @p{inb (PIC_SLAVE_BASE + 1)}.
 *    2. Use the macro
 *       @p{outb (PIC_SLAVE_BASE + 1, (uint8_t) (mask | (1U << (irq - 8U))))}.
 * 4. Return @p{(EOK)}. @llrref{LLRQ_PIC_POK_PIC_MASK_02},
 *    @llrref{LLRQ_PIC_POK_PIC_MASK_03}
 *
 * @calls
 * - x86_inb()
 * - x86_outb()
 */
int32_t pok_pic_mask (uint8_t irq)
{
   uint8_t mask;

   if (irq > 15U)
   {
      return (EINVAL);
   }

   if (irq < 8U)
   {
      mask = inb (PIC_MASTER_BASE + 1);
      outb (PIC_MASTER_BASE + 1, (uint8_t) (mask | (1U << irq)));
   }
   else
   {
      mask = inb (PIC_SLAVE_BASE + 1);
      outb (PIC_SLAVE_BASE + 1, (uint8_t) (mask | (1U << (irq - 8U))));
   }

   return (EOK);
}

/**
 * @funcname pok_pic_unmask
 *
 * @description
 * Unmasks (enables) one IRQ line of the interrupt controllers.
 *
 * @params
 * @table
 * @row{irq, uint8_t, [in] The IRQ line, 0-15.}
 * @endtable
 *
 * @return EOK, or EINVAL if irq is above 15.
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{mask, uint8_t, The interrupt mask read from the controller}
 * @endtable
 *
 * @hlr
 * - @hlrid{HLRQ_PIC_POK_PIC_UNMASK_01}: If @p irq is from 0 to 15,
 *   @p pok_pic_unmask() shall unmask that IRQ line of the interrupt controllers
 *   and return @p{EOK}.
 *   @traced_from{SRQ_JET_INT_006}
 *   @traces_to{LLRQ_PIC_POK_PIC_UNMASK_02, LLRQ_PIC_POK_PIC_UNMASK_03}
 * - @hlrid{HLRQ_PIC_POK_PIC_UNMASK_02}: If @p irq is greater than 15,
 *   @p pok_pic_unmask() shall return @p{EINVAL} without unmasking a
 *   line.
 *   @traced_from{SRQ_JET_INT_006}
 *   @traces_to{LLRQ_PIC_POK_PIC_UNMASK_01}
 *
 * @llr
 * - @llrid{LLRQ_PIC_POK_PIC_UNMASK_01}: If @p irq is greater than 15,
 *   @p pok_pic_unmask() shall return @p{EINVAL} without reading or
 *   writing a port.
 *   @traced_from{HLRQ_PIC_POK_PIC_UNMASK_02}
 * - @llrid{LLRQ_PIC_POK_PIC_UNMASK_02}: If @p irq is less than 8,
 *   @p pok_pic_unmask() shall read the byte at @p{PIC_MASTER_BASE + 1} with
 *   @p inb(), write it back with @p outb() with its bit @p irq cleared, and
 *   return @p{EOK}.
 *   @traced_from{HLRQ_PIC_POK_PIC_UNMASK_01}
 * - @llrid{LLRQ_PIC_POK_PIC_UNMASK_03}: If @p irq is from 8 to 15,
 *   @p pok_pic_unmask() shall read the byte at @p{PIC_SLAVE_BASE + 1} with
 *   @p inb(), write it back with @p outb() with its bit @p irq minus 8 cleared,
 *   and return @p{EOK}.
 *   @traced_from{HLRQ_PIC_POK_PIC_UNMASK_01}
 *
 * @design
 * 1. If @p irq is greater than @p{15U}: @llrref{LLRQ_PIC_POK_PIC_UNMASK_01}
 *    1. Return @p{(EINVAL)}.
 * 2. If @p irq is less than @p{8U}: @llrref{LLRQ_PIC_POK_PIC_UNMASK_02}
 *    1. Set @p mask to @p{inb(PIC_MASTER_BASE + 1)}.
 *    2. Use the macro
 *       @p{outb(PIC_MASTER_BASE + 1, (uint8_t) (mask & ~(1U << irq)))}.
 * 3. Otherwise: @llrref{LLRQ_PIC_POK_PIC_UNMASK_03}
 *    1. Set @p mask to @p{inb(PIC_SLAVE_BASE + 1)}.
 *    2. Use the macro
 *       @p{outb(PIC_SLAVE_BASE + 1, (uint8_t) (mask & ~(1U << (irq - 8U))))}.
 * 4. Return @p{(EOK)}. @llrref{LLRQ_PIC_POK_PIC_UNMASK_02},
 *    @llrref{LLRQ_PIC_POK_PIC_UNMASK_03}
 *
 * @calls
 * - x86_inb()
 * - x86_outb()
 */
int32_t pok_pic_unmask(uint8_t irq)
{
   uint8_t mask;

   if (irq > 15U) {
      return (EINVAL);
   }

   if (irq < 8U)
   {
      mask = inb(PIC_MASTER_BASE + 1);
      outb(PIC_MASTER_BASE + 1, (uint8_t) (mask & ~(1U << irq)));
   }
   else
   {
      mask = inb(PIC_SLAVE_BASE + 1);
      outb(PIC_SLAVE_BASE + 1, (uint8_t) (mask & ~(1U << (irq - 8U))));
   }

   return (EOK);
}

/**
 * @funcname pok_pic_eoi
 *
 * @description
 * Signals the end of an interrupt to the interrupt controllers, so that they
 * deliver the next one. Called by the interrupt handlers of the board.
 *
 * @params
 * @table
 * @row{irq, uint8_t, [in] The IRQ line that was handled, 0-15.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * None.
 *
 * @hlr
 * - @hlrid{HLRQ_PIC_POK_PIC_EOI_01}: @p pok_pic_eoi() shall acknowledge an
 *   interrupt at the interrupt controllers, so that they deliver the next one.
 *   @traced_from{SRQ_JET_INT_005}
 *   @traces_to{LLRQ_PIC_POK_PIC_EOI_01, LLRQ_PIC_POK_PIC_EOI_02}
 *
 * @llr
 * - @llrid{LLRQ_PIC_POK_PIC_EOI_01}: If and only if @p irq is 8 or more,
 *   @p pok_pic_eoi() shall first write @p{0x20} to @p{PIC_SLAVE_BASE} with
 *   @p outb().
 *   @traced_from{HLRQ_PIC_POK_PIC_EOI_01}
 * - @llrid{LLRQ_PIC_POK_PIC_EOI_02}: @p pok_pic_eoi() shall write @p{0x20} to
 *   @p{PIC_MASTER_BASE} with @p outb().
 *   @traced_from{HLRQ_PIC_POK_PIC_EOI_01}
 *
 * @design
 * 1. If @p irq is greater than or equal to @p{8U}:
 *    @llrref{LLRQ_PIC_POK_PIC_EOI_01}
 *    1. Use the macro @p{outb (PIC_SLAVE_BASE, 0x20)}.
 * 2. Use the macro @p{outb (PIC_MASTER_BASE, 0x20)}.
 *    @llrref{LLRQ_PIC_POK_PIC_EOI_02}
 *
 * @calls
 * - x86_outb()
 */
void pok_pic_eoi (uint8_t irq)
{
   if (irq >= 8U)
   {
      outb (PIC_SLAVE_BASE, 0x20);
   }

   outb (PIC_MASTER_BASE, 0x20);
}

