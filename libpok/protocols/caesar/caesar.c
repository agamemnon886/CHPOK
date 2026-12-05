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
 * Created by julien on Mon Dec  7 15:16:48 2009 
 *
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 * Modified by Kirill Brazhnikov, 2026-11-09: Doxygen headers for the file
 * and its functions.
 * Modified by Kirill Brazhnikov, 2026-11-14: The function headers no longer
 * have a step for the declaration of a local variable; the @locals table
 * describes it, and an initialized one is set in a step.
 * Modified by Kirill Brazhnikov, 2026-11-19: the designs of the functions are
 * None.: they are compiled only with POK_NEEDS_PROTOCOLS_CAESAR, which no
 * configuration defines.
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 * The modifications are distributed under the POK licence
 * (BSD-2-Clause, see POK-LICENSE).
 */

/**
 * @file
 * The Caesar marshalling of libpok's protocols: functions to crypt and
 * uncrypt data using the Caesar cipher, every byte shifted by 4 (written
 * by Julien Delange for POK).
 */

#include <config.h>

#include <protocols/caesar.h>
#include <string.h>
#include <types.h>

#ifdef POK_NEEDS_PROTOCOLS_CAESAR

/**
 * @funcname pok_protocols_caesar_marshall
 *
 * @description
 * Marshalls data: every byte is shifted by 4 (modulo 255); the crypted data has
 * the same size as the data.
 *
 * @params
 * @table
 * @row{uncrypted_data, void *, [in] The data.}
 * @row{uncrypted_size, pok_size_t, [in] Its size.}
 * @row{crypted_data, void *, [out] Where the crypted data is stored.}
 * @row{crypted_size, size_t *, [out] Where its size is stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{crypted, uint8_t *, The crypted data, as bytes}
 * @row{tmp, size_t, The index of the byte}
 * @row{uncrypted, uint8_t *, The data, as bytes}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * None.
 *
 * @calls
 * None.
 */
void pok_protocols_caesar_marshall (void* uncrypted_data, pok_size_t uncrypted_size, void* crypted_data, size_t* crypted_size)
{
   uint8_t* uncrypted;
   uint8_t* crypted;
   size_t   tmp;

   uncrypted   = (uint8_t*) uncrypted_data;
   crypted     = (uint8_t*) crypted_data;

   for (tmp = 0 ; tmp < uncrypted_size ; tmp++)
   {
         crypted[tmp] = (uncrypted[tmp] + 4) % 255;
   }

   *crypted_size = uncrypted_size;
}


/**
 * @funcname pok_protocols_caesar_unmarshall
 *
 * @description
 * Unmarshalls data: every byte is shifted back by 4 (modulo 255); the data has
 * the same size as the crypted data.
 *
 * @params
 * @table
 * @row{crypted_data, void *, [in] The crypted data.}
 * @row{crypted_size, pok_size_t, [in] Its size.}
 * @row{uncrypted_data, void *, [out] Where the data is stored.}
 * @row{uncrypted_size, size_t *, [out] Where its size is stored.}
 * @endtable
 *
 * @globals
 * None.
 *
 * @locals
 * @table
 * @row{crypted, uint8_t *, The crypted data, as bytes}
 * @row{tmp, size_t, The index of the byte}
 * @row{uncrypted, uint8_t *, The data, as bytes}
 * @endtable
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * None.
 *
 * @calls
 * None.
 */
void pok_protocols_caesar_unmarshall (void* crypted_data, pok_size_t crypted_size, void* uncrypted_data, size_t* uncrypted_size)
{
   uint8_t* uncrypted;
   uint8_t* crypted;
   size_t   tmp;

   uncrypted   = (uint8_t*) uncrypted_data;
   crypted     = (uint8_t*) crypted_data;

   for (tmp = 0 ; tmp < crypted_size ; tmp++)
   {
         uncrypted[tmp] = (crypted[tmp] - 4) % 255;
   }

   *uncrypted_size = crypted_size;
}

#endif

