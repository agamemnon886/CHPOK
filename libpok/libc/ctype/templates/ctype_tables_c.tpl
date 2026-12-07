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
 */

#include "ctype_internal.h"
#include "{{header}}"

/*
 * MISRA C:2025 Rule 5.10 deviation (this file): the tables are objects of the
 * C library that the application doesn't use, so their names are reserved for
 * the implementation (__libc_), as the standard requires.
 */

const uint8_t __libc_ctype_class_{{locale.c_name}}[CTYPE_TABLE_SIZE] = {
      0, // EOF(-1)
{%for l in range(32) %}
    {%+for c in range(8) %}{%if not loop.first%} {%endif%}{{"%#04x"| format(locale.get_mask(c + l * 8))}},{%endfor%}
 /* {{l * 8}}-{{l*8+7}}*/{{'\n'}}{%endfor%}
};

const int __libc_ctype_lower_{{locale.c_name}}[CTYPE_TABLE_SIZE] = {
    -1, // EOF(-1)
{%for l in range(32) %}
    {%+for c in range(8) %}{%if not loop.first%} {%endif%}{{"%3s"| format(locale.tolower(c + l * 8))}},{%endfor%}
 /* {{l * 8}}-{{l*8+7}}*/{{'\n'}}{%endfor%}
};

const int __libc_ctype_upper_{{locale.c_name}}[CTYPE_TABLE_SIZE] = {
    -1, // EOF(-1)
{%for l in range(32) %}
    {%+for c in range(8) %}{%if not loop.first%} {%endif%}{{"%3s"| format(locale.toupper(c + l * 8))}},{%endfor%}
 /* {{l * 8}}-{{l*8+7}}*/{{'\n'}}{%endfor%}
};
