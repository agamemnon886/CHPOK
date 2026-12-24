/* Modified by Kirill Brazhnikov, 2026-11-04: MISRA C:2025: include guard;
 * the macro parameters and results are parenthesized and the constants are
 * unsigned.
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the macros and types are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the Doxygen comments are written
 * with the commands of misc/docs/Doxyfile.common (README.md, "Commands"):
 * code as @p, the tables as @table and @row (@params_macro and @d for
 * macros), the trace lists as @traced_from and @traces_to, the names in
 * @funcname, @typename, @macroname and @calls without backticks.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: one space on each side of the
 * binary operators.
 */
#ifndef UDP_IP_IP_ADDR_H
#define UDP_IP_IP_ADDR_H

/**
 * @macroname IP_ADDR
 *
 * @description
 * The IPv4 address a.b.c.d as a 32-bit value (a the most significant byte).
 *
 * @params_macro
 * @row{a, @d{The first byte.}}
 * @row{b, @d{The second byte.}}
 * @row{c, @d{The third byte.}}
 * @row{d, @d{The fourth byte.}}
 * @endtable
 */
#define IP_ADDR(a,b,c,d) (((uint32_t)((a) & 0xffU) << 24) | \
                          ((uint32_t)((b) & 0xffU) << 16) | \
                          ((uint32_t)((c) & 0xffU) << 8) |  \
                           (uint32_t)((d) & 0xffU))

/**
 * @macroname IP_PRINT
 *
 * @description
 * The four bytes of an IPv4 address, as printf() arguments.
 *
 * @params_macro
 * @row{X, @d{The address (32 bits).}}
 * @endtable
 */
#define IP_PRINT(X) (((X) >> 24) & 0xffU), (((X) >> 16) & 0xffU), \
                    (((X) >> 8) & 0xffU), ((X) & 0xffU)

#endif /* UDP_IP_IP_ADDR_H */
