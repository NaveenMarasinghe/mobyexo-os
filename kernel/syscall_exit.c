#include <syscall_exit.h>
#include <interrupts.h>
#include <printk.h>

extern void launch_user();
extern void reload_user();
extern task_t *user_task;
extern addr_t stack_top;

void syscall_exit(uint8_t status) {
    do_exit(user_task, status);
}

int do_exit(task_t *t, uint8_t status) {
    //launch_user never returns. Therefore
    //stack never unwinds, hence we need to
    //reset rsp every time before we launch_user.
    //We can set rsp to initial kernel stack without
    //any side effects at this point.
    addr_t st_addr = (addr_t)&stack_top;
    __asm__ __volatile__ (
        "movq %1, %%rdi\n"
        "movq %0, %%rsp\n"
        "callq reload_user"
        :
        :"m"(st_addr), "m"(t)
    );
    return 0;
}

