/* Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: self_t is documented; port_ops_t
 * is the type of the port operations of the generated glue code.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: the glue code isn't generated any
 * more (a comment).
 */
#ifndef COMMON_H
#define COMMON_H

#include <stdio.h>
#include <types.h>


/**
 * @typename self_t
 *
 * @description
 * A component, as the operations of an interface get it (each component
 * converts it to its own type).
 */
typedef void self_t;

/**
 * @typename port_ops_t
 *
 * @description
 * A port of an array of output ports of a component, in the glue code of a
 * partition: the operations of the interface and the component that implements
 * them.
 */
typedef struct {
    void *ops; /**< The operations of the interface. */
    void *owner; /**< The component that implements them. */
} port_ops_t;

#endif
