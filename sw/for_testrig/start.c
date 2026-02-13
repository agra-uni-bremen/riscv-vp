/* start.c — Bare-metal 32-bit CHERI-RISC-V startup */
/*#include <stdint.h>
#include <stddef.h>   

extern int main(void);
extern void init_globals(void);

extern char _stack_bottom[];
extern char _stack_top[];

__attribute__((noreturn))
void _start(void)
{
    /* --- 1) Derive stack capability --- */
 /**   void *ddc = __builtin_cheri_global_data_get();
    size_t stack_size = (size_t)(_stack_top - _stack_bottom);

    void *stack_cap = __builtin_cheri_bounds_set(ddc, stack_size);
    stack_cap = __builtin_cheri_address_set(stack_cap, (uintptr_t)_stack_bottom);

    /* Install stack pointer */
  //  __asm__ volatile("cmove csp, %0" :: "C"(stack_cap));

    /* --- 3) Call main() --- */
   // int ret = main();

    /* --- 4) Exit --- */
    //register long a7 __asm__("a7") = 93;  // SYS_exit
    //register long a0 __asm__("a0") = ret;
    //__asm__ volatile("ecall" : : "r"(a7), "r"(a0));

  //  __builtin_unreachable();
//}
