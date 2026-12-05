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
 * None.: they are compiled only with POK_NEEDS_PROTOCOLS_DES, which no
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
 * DES crypto protocol: a wrapper that interfaces with OpenSSL functions.
 * It sets the crypto key, initialisation string and calls OpenSSL
 * function to crypts data (written by Julien Delange for POK, 2009).
 */

#include <config.h>

#include <protocols/des.h>
#include <string.h>
#include <types.h>
#include "des.h"

#ifdef POK_NEEDS_PROTOCOLS_DES

unsigned char initVector[8] = POK_PROTOCOLS_DES_INIT;

static unsigned char cbc_key [8]= POK_PROTOCOLS_DES_KEY;

int pok_protocols_des_is_init = 0;

/**
 * @funcname pok_protocols_des_init
 *
 * @description
 * Initializes the DES protocol (once).
 *
 * @globals
 * @table
 * @row{pok_protocols_des_is_init, int, Whether the protocol is initialized}
 * @endtable
 *
 * @locals
 * None.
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
void pok_protocols_des_init ()
{
   if (pok_protocols_des_is_init == 1)
   {
      return;
   }

   pok_protocols_des_is_init = 1;

}

/**
 * @funcname pok_protocols_des_marshall
 *
 * @description
 * Encrypts data with DES in CBC mode (fixed key and vector).
 *
 * @params
 * @table
 * @row{uncrypted_data, void *, [in] The data.}
 * @row{uncrypted_size, pok_size_t, [in] Its size.}
 * @row{crypted_data, void *, [out] Where the encrypted data is stored.}
 * @row{crypted_size, size_t *, [out] Where its size (8) is stored.}
 * @endtable
 *
 * @globals
 * @table
 * @row{cbc_key, unsigned char[8], The fixed key}
 * @row{initVector, unsigned char[8], The fixed initialization vector}
 * @endtable
 *
 * @locals
 * @table
 * @row{ivec, DES_cblock, The initialization vector}
 * @row{schedule, DES_key_schedule, The key schedule}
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
 * - DES_set_key_checked()
 * - memcpy()
 * - DES_ncbc_encrypt()
 */
void pok_protocols_des_marshall (void* uncrypted_data, pok_size_t uncrypted_size, void* crypted_data, size_t* crypted_size)
{
   DES_cblock ivec;
   DES_key_schedule schedule;

   DES_set_key_checked (&cbc_key, &schedule);

   memcpy(ivec,initVector,sizeof(initVector));

   DES_ncbc_encrypt(uncrypted_data, crypted_data, uncrypted_size, &schedule, &ivec, DES_ENCRYPT);
   *crypted_size = 8;
}


/**
 * @funcname pok_protocols_des_unmarshall
 *
 * @description
 * Decrypts data with DES in CBC mode (fixed key and vector).
 *
 * @params
 * @table
 * @row{crypted_data, void *, [in] The encrypted data.}
 * @row{crypted_size, pok_size_t, [in] Its size.}
 * @row{uncrypted_data, void *, [out] Where the data is stored.}
 * @row{uncrypted_size, size_t *, [out] Where its size (8) is stored.}
 * @endtable
 *
 * @globals
 * @table
 * @row{cbc_key, unsigned char[8], The fixed key}
 * @row{initVector, unsigned char[8], The fixed initialization vector}
 * @endtable
 *
 * @locals
 * @table
 * @row{ivec, DES_cblock, The initialization vector}
 * @row{schedule, DES_key_schedule, The key schedule}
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
 * - DES_set_key_checked()
 * - memcpy()
 * - DES_ncbc_encrypt()
 */
void pok_protocols_des_unmarshall (void* crypted_data, pok_size_t crypted_size, void* uncrypted_data, size_t* uncrypted_size)
{
   DES_cblock ivec;
   DES_key_schedule schedule;

   DES_set_key_checked (&cbc_key, &schedule);

   memcpy(ivec,initVector,sizeof(initVector));
   DES_ncbc_encrypt(crypted_data, uncrypted_data, crypted_size, &schedule, &ivec, DES_DECRYPT);

   *uncrypted_size = 8;
}

#endif

