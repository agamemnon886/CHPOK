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
 * Created by julien on Mon Nov 30 20:42:30 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 * Modified by Kirill Brazhnikov, 2026-11-09: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-11: the Doxygen comments that don't
 * document a function definition are plain comments, so that only the function
 * headers are in the function documentation.
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 * Modified by Kirill Brazhnikov, 2026-11-14: the Doxygen comment of the file is
 * removed (header files are not documented).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#ifndef __LIBPOK_PROTOCOLS_DES_H__
#define __LIBPOK_PROTOCOLS_DES_H__

#include <config.h>

#include <types.h>

/**
 * @macroname pok_protocols_des_data_t
 *
 * @description
 * The type of the data that the DES protocol encrypts.
 */
#define pok_protocols_des_data_t uint64_t

#ifdef POK_NEEDS_PROTOCOLS_DES
/*
 * Function that uncrypts data.
 */
/** @prototypes */
void pok_protocols_des_unmarshall (void* crypted_data, pok_size_t crypted_size, void* uncrypted_data, size_t* uncrypted_size);

/*
 * Function that crypts data.
 */
void pok_protocols_des_marshall (void* uncrypted_data, pok_size_t uncrypted_size, void* crypted_data, size_t* crypted_size);
/** @endprototypes */

/*
 * The key for the DES protocol is on 8 bytes and is
 * defined by the macro POK_PROTOCOLS_DES_KEY
 */
#ifndef POK_PROTOCOLS_DES_KEY

/**
 * @macroname POK_PROTOCOLS_DES_KEY
 *
 * @description
 * The key of the DES protocol (8 bytes); the configuration may define its own.
 */
#define POK_PROTOCOLS_DES_KEY {0x01,0x23,0x45,0x67,0x89,0xab,0xcd,0xef}
#endif

/*
 * The init vector for the DES protocol is on 8 bytes
 * defined by the macro POK_PROTOCOLS_DES_INIT
 */
#ifndef POK_PROTOCOLS_DES_INIT

/**
 * @macroname POK_PROTOCOLS_DES_INIT
 *
 * @description
 * The initialization vector of the DES protocol (8 bytes); the configuration
 * may define its own.
 */
#define POK_PROTOCOLS_DES_INIT {0xfe,0xdc,0xba,0x98,0x76,0x54,0x32,0x10}
#endif

#endif

#endif
