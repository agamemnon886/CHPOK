/* Modified by Kirill Brazhnikov, 2026-11-02: MISRA C:2025: the header
 * guard isn't a reserved identifier.
 *
 * Modified by Kirill Brazhnikov, 2026-11-13: the function declarations are
 * hidden from Doxygen (\cond): only the definitions of the functions are
 * documented.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function declarations are
 * hidden from Doxygen by the prototypes commands of
 * misc/docs/Doxyfile.common (README.md, "Commands").
 */
#ifndef POK_MEM_H
#define POK_MEM_H

/* TODO: Whole header should be removed when functionality becomes not needed. */

/* 
 * Return physical address for given user space address.
 * 
 * Return 0 if memory cannot be accessed by the user.
 */
/** @prototypes */
uintptr_t pok_virt_to_phys(uintptr_t virt);
/* 
 * Return user space address for given physical address.
 * 
 * Return 0 if memory cannot be accessed by the user.
 */
uintptr_t pok_phys_to_virt(uintptr_t phys);
/** @endprototypes */

#endif
