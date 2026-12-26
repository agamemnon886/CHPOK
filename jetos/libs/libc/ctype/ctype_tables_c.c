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
 * Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025 Rule 8.4: the
 * header that declares the tables is included.
 *
 * Modified by Kirill Brazhnikov, 2026-12-07: the tables are const and have
 * names reserved for the implementation (__libc_ctype_*), so that they don't
 * take names of the application; the classes are uint8_t (were unsigned
 * char).
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: this file is a source now. It was
 * generated from ctype_c.yaml and templates/ctype_tables_c.tpl, which are
 * removed. The table of the classes has names (CTC_...) instead of numbers.
 */

#include "ctype_internal.h"
#include "ctype_tables_c.h"

/*
 * MISRA C:2025 Rule 5.10 deviation (this file): the tables are objects of the
 * C library that the application doesn't use, so their names are reserved for
 * the implementation (__libc_), as the standard requires.
 */

/* The classes of each character (CTC_..., ctype_internal.h), EOF first. */
const uint8_t __libc_ctype_class_C[CTYPE_TABLE_SIZE] = {
    CTC_NONE, // EOF (-1)
    CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, // 0 to 3
    CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, // 4 to 7
    CTC_CNTRL, CTC_TAB, CTC_CNTRL_SPACE, CTC_CNTRL_SPACE, // 8 to 11
    CTC_CNTRL_SPACE, CTC_CNTRL_SPACE, CTC_CNTRL, CTC_CNTRL, // 12 to 15
    CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, // 16 to 19
    CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, // 20 to 23
    CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, // 24 to 27
    CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, CTC_CNTRL, // 28 to 31
    CTC_SPACE, CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, // 32: space ! " #
    CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, // 36: $ % & '
    CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, // 40: ( ) * +
    CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, // 44: , - . /
    CTC_DIGIT, CTC_DIGIT, CTC_DIGIT, CTC_DIGIT, // 48: 0 1 2 3
    CTC_DIGIT, CTC_DIGIT, CTC_DIGIT, CTC_DIGIT, // 52: 4 5 6 7
    CTC_DIGIT, CTC_DIGIT, CTC_PUNCT, CTC_PUNCT, // 56: 8 9 : ;
    CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, // 60: < = > ?
    CTC_PUNCT, CTC_UPPER_HEX, CTC_UPPER_HEX, CTC_UPPER_HEX, // 64: @ A B C
    CTC_UPPER_HEX, CTC_UPPER_HEX, CTC_UPPER_HEX, CTC_UPPER, // 68: D E F G
    CTC_UPPER, CTC_UPPER, CTC_UPPER, CTC_UPPER, // 72: H I J K
    CTC_UPPER, CTC_UPPER, CTC_UPPER, CTC_UPPER, // 76: L M N O
    CTC_UPPER, CTC_UPPER, CTC_UPPER, CTC_UPPER, // 80: P Q R S
    CTC_UPPER, CTC_UPPER, CTC_UPPER, CTC_UPPER, // 84: T U V W
    CTC_UPPER, CTC_UPPER, CTC_UPPER, CTC_PUNCT, // 88: X Y Z [
    CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, // 92: \ ] ^ _
    CTC_PUNCT, CTC_LOWER_HEX, CTC_LOWER_HEX, CTC_LOWER_HEX, // 96: ` a b c
    CTC_LOWER_HEX, CTC_LOWER_HEX, CTC_LOWER_HEX, CTC_LOWER, // 100: d e f g
    CTC_LOWER, CTC_LOWER, CTC_LOWER, CTC_LOWER, // 104: h i j k
    CTC_LOWER, CTC_LOWER, CTC_LOWER, CTC_LOWER, // 108: l m n o
    CTC_LOWER, CTC_LOWER, CTC_LOWER, CTC_LOWER, // 112: p q r s
    CTC_LOWER, CTC_LOWER, CTC_LOWER, CTC_LOWER, // 116: t u v w
    CTC_LOWER, CTC_LOWER, CTC_LOWER, CTC_PUNCT, // 120: x y z {
    CTC_PUNCT, CTC_PUNCT, CTC_PUNCT, CTC_CNTRL, // 124: | } ~ DEL
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 128 to 131
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 132 to 135
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 136 to 139
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 140 to 143
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 144 to 147
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 148 to 151
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 152 to 155
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 156 to 159
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 160 to 163
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 164 to 167
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 168 to 171
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 172 to 175
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 176 to 179
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 180 to 183
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 184 to 187
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 188 to 191
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 192 to 195
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 196 to 199
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 200 to 203
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 204 to 207
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 208 to 211
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 212 to 215
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 216 to 219
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 220 to 223
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 224 to 227
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 228 to 231
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 232 to 235
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 236 to 239
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 240 to 243
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 244 to 247
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 248 to 251
    CTC_NONE, CTC_NONE, CTC_NONE, CTC_NONE, // 252 to 255
};

/*
 * The lower-case letter of each upper-case letter, and every other character
 * itself, EOF first.
 */
const int __libc_ctype_lower_C[CTYPE_TABLE_SIZE] = {
    -1, // EOF(-1)
      0,   1,   2,   3,   4,   5,   6,   7, /* 0-7*/
      8,   9,  10,  11,  12,  13,  14,  15, /* 8-15*/
     16,  17,  18,  19,  20,  21,  22,  23, /* 16-23*/
     24,  25,  26,  27,  28,  29,  30,  31, /* 24-31*/
     32,  33,  34,  35,  36,  37,  38,  39, /* 32-39*/
     40,  41,  42,  43,  44,  45,  46,  47, /* 40-47*/
     48,  49,  50,  51,  52,  53,  54,  55, /* 48-55*/
     56,  57,  58,  59,  60,  61,  62,  63, /* 56-63*/
     64,  97,  98,  99, 100, 101, 102, 103, /* 64-71*/
    104, 105, 106, 107, 108, 109, 110, 111, /* 72-79*/
    112, 113, 114, 115, 116, 117, 118, 119, /* 80-87*/
    120, 121, 122,  91,  92,  93,  94,  95, /* 88-95*/
     96,  97,  98,  99, 100, 101, 102, 103, /* 96-103*/
    104, 105, 106, 107, 108, 109, 110, 111, /* 104-111*/
    112, 113, 114, 115, 116, 117, 118, 119, /* 112-119*/
    120, 121, 122, 123, 124, 125, 126, 127, /* 120-127*/
    128, 129, 130, 131, 132, 133, 134, 135, /* 128-135*/
    136, 137, 138, 139, 140, 141, 142, 143, /* 136-143*/
    144, 145, 146, 147, 148, 149, 150, 151, /* 144-151*/
    152, 153, 154, 155, 156, 157, 158, 159, /* 152-159*/
    160, 161, 162, 163, 164, 165, 166, 167, /* 160-167*/
    168, 169, 170, 171, 172, 173, 174, 175, /* 168-175*/
    176, 177, 178, 179, 180, 181, 182, 183, /* 176-183*/
    184, 185, 186, 187, 188, 189, 190, 191, /* 184-191*/
    192, 193, 194, 195, 196, 197, 198, 199, /* 192-199*/
    200, 201, 202, 203, 204, 205, 206, 207, /* 200-207*/
    208, 209, 210, 211, 212, 213, 214, 215, /* 208-215*/
    216, 217, 218, 219, 220, 221, 222, 223, /* 216-223*/
    224, 225, 226, 227, 228, 229, 230, 231, /* 224-231*/
    232, 233, 234, 235, 236, 237, 238, 239, /* 232-239*/
    240, 241, 242, 243, 244, 245, 246, 247, /* 240-247*/
    248, 249, 250, 251, 252, 253, 254, 255, /* 248-255*/
};

/*
 * The upper-case letter of each lower-case letter, and every other character
 * itself, EOF first.
 */
const int __libc_ctype_upper_C[CTYPE_TABLE_SIZE] = {
    -1, // EOF(-1)
      0,   1,   2,   3,   4,   5,   6,   7, /* 0-7*/
      8,   9,  10,  11,  12,  13,  14,  15, /* 8-15*/
     16,  17,  18,  19,  20,  21,  22,  23, /* 16-23*/
     24,  25,  26,  27,  28,  29,  30,  31, /* 24-31*/
     32,  33,  34,  35,  36,  37,  38,  39, /* 32-39*/
     40,  41,  42,  43,  44,  45,  46,  47, /* 40-47*/
     48,  49,  50,  51,  52,  53,  54,  55, /* 48-55*/
     56,  57,  58,  59,  60,  61,  62,  63, /* 56-63*/
     64,  65,  66,  67,  68,  69,  70,  71, /* 64-71*/
     72,  73,  74,  75,  76,  77,  78,  79, /* 72-79*/
     80,  81,  82,  83,  84,  85,  86,  87, /* 80-87*/
     88,  89,  90,  91,  92,  93,  94,  95, /* 88-95*/
     96,  65,  66,  67,  68,  69,  70,  71, /* 96-103*/
     72,  73,  74,  75,  76,  77,  78,  79, /* 104-111*/
     80,  81,  82,  83,  84,  85,  86,  87, /* 112-119*/
     88,  89,  90, 123, 124, 125, 126, 127, /* 120-127*/
    128, 129, 130, 131, 132, 133, 134, 135, /* 128-135*/
    136, 137, 138, 139, 140, 141, 142, 143, /* 136-143*/
    144, 145, 146, 147, 148, 149, 150, 151, /* 144-151*/
    152, 153, 154, 155, 156, 157, 158, 159, /* 152-159*/
    160, 161, 162, 163, 164, 165, 166, 167, /* 160-167*/
    168, 169, 170, 171, 172, 173, 174, 175, /* 168-175*/
    176, 177, 178, 179, 180, 181, 182, 183, /* 176-183*/
    184, 185, 186, 187, 188, 189, 190, 191, /* 184-191*/
    192, 193, 194, 195, 196, 197, 198, 199, /* 192-199*/
    200, 201, 202, 203, 204, 205, 206, 207, /* 200-207*/
    208, 209, 210, 211, 212, 213, 214, 215, /* 208-215*/
    216, 217, 218, 219, 220, 221, 222, 223, /* 216-223*/
    224, 225, 226, 227, 228, 229, 230, 231, /* 224-231*/
    232, 233, 234, 235, 236, 237, 238, 239, /* 232-239*/
    240, 241, 242, 243, 244, 245, 246, 247, /* 240-247*/
    248, 249, 250, 251, 252, 253, 254, 255, /* 248-255*/
};
