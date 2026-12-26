/* Modified by Kirill Brazhnikov, 2026-12-24: (void) for a function without
 * parameters. */

#include <stdio.h>

void __components_activity__(void);
void __components_init__(void);

void glue_activity(void)
{
    __components_activity__();
}

void glue_main(void)
{
    __components_init__();
}
