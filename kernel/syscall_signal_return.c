#include <syscall_signal_return.h>
#include <printk.h>
#include <signal.h>
#include <regs.h>

extern task_t *user_task;
extern addr_t stack_top;

extern void launch_user();
extern void reload_user();

void syscall_signal_return() {
    do_signal_return(user_task);
}

int do_signal_return(task_t *t) {
    switch (t->pending_signal) {
        case SIGSEGV:
            sigsegv_return(t);
            break;
        default:
            break;
    }
    return 0;
}

void exit_on_signal_return(task_t *t) {
    addr_t st_addr = (addr_t)&stack_top;
    __asm__ __volatile__ (
        "movq %1, %%rdi\n"
        "movq %0, %%rsp\n"
        "callq reload_user"
        :
        :"m"(st_addr), "m"(t)
    );
}

void sigsegv_return(task_t *t) {
    printk("SIGSEGV: Killing user_task!\n");
    //segfault hppens synchronously. it never happens while in kernel mode.
    //therefore take liberty to kill the user_task. No need to call
    //resume_after_signal_iret either because we are going to kill it.
    //resume_after_signal_iret();
    exit_on_signal_return(t);
}

