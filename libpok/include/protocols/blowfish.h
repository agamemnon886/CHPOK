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
 * Created by julien on Fri Dec 11 16:32:31 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 * Modified by Kirill Brazhnikov, 2026-11-19: the value of POK_BLOWFISH_KEY
 * has a space after each comma and spans two lines, so that the
 * documentation can break it (the same tokens).
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks; the
 * function declarations of a header are hidden by the prototypes commands.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

#include <config.h>

#include <types.h>

/**
 * @macroname pok_protocols_blowfish_data_t
 *
 * @description
 * The type of the data that the blowfish protocol encrypts.
 */
#define pok_protocols_blowfish_data_t uint64_t

#ifdef POK_NEEDS_PROTOCOLS_BLOWFISH

/** @prototypes */
void pok_protocols_blowfish_marshall (void* uncrypted_data, size_t uncrypted_size, void* crypted_data, size_t* crypted_size);


void pok_protocols_blowfish_unmarshall (void* crypted_data, size_t crypted_size, void* uncrypted_data, size_t* uncrypted_size);
/** @endprototypes */

#ifndef POK_BLOWFISH_KEY

/**
 * @macroname POK_BLOWFISH_KEY
 *
 * @description
 * The key of the blowfish protocol (16 bytes); the configuration may define its
 * own.
 */
#define POK_BLOWFISH_KEY {0x01, 0x23, 0x45, 0x67, 0x89, 0xab, 0xcd, 0xef, \
                          0xf0, 0xe1, 0xd2, 0xc3, 0xb4, 0xa5, 0x96, 0x87}
#endif

#ifndef POK_BLOWFISH_INIT

/**
 * @macroname POK_BLOWFISH_INIT
 *
 * @description
 * The initialization vector of the blowfish protocol (8 bytes); the
 * configuration may define its own.
 */
#define POK_BLOWFISH_INIT {0xfe,0xdc,0xba,0x98,0x76,0x54,0x32,0x10}
#endif

#endif
