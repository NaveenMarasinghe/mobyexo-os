#ifndef __SYSCALL_SIGNAL_RETURN__
#define __SYSCALL_SIGNAL_RETURN__

#include <types.h>
#include <task.h>

void syscall_signal_return();

int do_signal_return(task_t *t);

void exit_on_signal_return(task_t *t);

void sigsegv_return(task_t *t);

#endif //__SYSCALL_EXIT__

