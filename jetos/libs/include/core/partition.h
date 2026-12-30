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
 * Created by julien on Mon Jan 19 14:18:51 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 * Modified by Kirill Brazhnikov, 2026-11-13: the unused macro
 * pok_current_partition_preemption_disabled is removed.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * Modified by Kirill Brazhnikov, 2026-12-06: it includes <uapi/jetos_errno.h>
 * for the POK_ERRNO_* codes instead of <errno.h>, which is now the <errno.h>
 * of POSIX.1-2024.
 * Modified by Kirill Brazhnikov, 2026-12-12: it includes <errno.h>
 * (posix/include/errno.h), the error numbers of POSIX, instead of
 * <uapi/jetos_errno.h>, which is removed.
 * Modified by Kirill Brazhnikov, 2026-12-27: the comments use the present names
 * of the libraries.
 * Modified by Kirill Brazhnikov, 2026-12-30: jet_libs_init().
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#ifndef POK_PARTITION_H
#define POK_PARTITION_H

#include <config.h>

#include <core/dependencies.h>

#ifdef POK_NEEDS_PARTITIONS

#include <types.h>
#include <errno.h>

#include <uapi/partition_types.h>
#include <uapi/partition_arinc_types.h>

#include <core/syscall.h>

/**
 * @macroname pok_partition_set_mode
 *
 * @description
 * The name of the system call pok_partition_set_mode_current() in the
 * libraries.
 */
#define pok_partition_set_mode pok_partition_set_mode_current

/**
 * @macroname pok_partition_inc_lock_level
 *
 * @description
 * The name of the system call pok_current_partition_inc_lock_level() in the
 * libraries.
 */
#define pok_partition_inc_lock_level pok_current_partition_inc_lock_level

/**
 * @macroname pok_partition_dec_lock_level
 *
 * @description
 * The name of the system call pok_current_partition_dec_lock_level() in the
 * libraries.
 */
#define pok_partition_dec_lock_level pok_current_partition_dec_lock_level

/** @prototypes */
/*
 * Prepares all libraries: the entry of a partition calls it before anything
 * else.
 */
void jet_libs_init(void);
/** @endprototypes */

#endif

#endif /* POK_PARTITION_H */
