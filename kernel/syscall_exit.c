#include <syscall_exit.h>
#include <syscall_exec.h>
#include <interrupts.h>
#include <printk.h>

extern void launch_user();
extern void reload_user();
extern task_t *user_task;
extern addr_t stack_top;

void syscall_exit(uint8_t status) {
    printk("syscall_exit: Program exiting with status %d, switching to shell\n", status);
    do_exit(user_task, status);
}

int do_exit(task_t *t, uint8_t status) {
    // Instead of reloading the same program, switch to shell
    // Free the current task first
    if (t) {
        task_free(t);
    }
    
    // Reset kernel stack and load shell
    addr_t st_addr = (addr_t)&stack_top;
    __asm__ __volatile__ (
        "movq %0, %%rsp\n"
        :
        :"m"(st_addr)
    );
    
    // Load shell program (PROG_SHELL = 1)
    do_exec(PROG_SHELL);
    
    // Should never reach here
    return 0;
}

