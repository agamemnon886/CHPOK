{# Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: user pointers are
   marked JET_USER (__user was a reserved identifier). -#}
{# Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025: the wrappers of
   syscalls without arguments cast the unused args to void. -#}
{# Modified by Kirill Brazhnikov, 2026-11-03: MISRA C:2025 Rule 8.5: the
   syscall implementation is no longer declared again here; the core header
   that <core/syscall.h> includes declares it. Long lines are wrapped at 80
   columns. -#}
{# Modified by Kirill Brazhnikov, 2026-11-08: a Doxygen header for each
   wrapper (the format of the function documentation, see README.md). -#}
{# Modified by Kirill Brazhnikov, 2026-11-14: the wrappers (static inline
   functions of a header) have a plain comment instead of a Doxygen header;
   pok_ret_t is renamed pok_ret_e (the enum types are named with _e). -#}
{# Modified by Kirill Brazhnikov, 2026-12-12: the syscall functions return
 # int32_t (EOK or an error number of <errno.h>) instead of pok_ret_e. #}
{# TODO: Copyright there -#}
{% macro full_type(arg) -%}
{{arg.arg_type}}{%if arg.is_pointer%} JET_USER{%endif%}
{%- endmacro %}
/*
 * The kernel's wrapper of the syscall
 * {{sd.syscall_id}}:
 * calls {{sd.func}}()
 * with the arguments of the syscall, converted to their types (generated
 * from syscall_map_arinc.h.in).
 */
static inline int32_t pok_syscall_wrapper_{{sd.syscall_id}}(
    const pok_syscall_args_t* args)
{
{% if not sd.args %}
    (void) args;
{% endif %}
    return {{sd.func}}({% for arg in sd.args %}{{''}}
        ({{full_type(arg)}})args->arg{{loop.index}}{%if not loop.last %},{%+endif%}
                       {%- endfor%}
);
}
