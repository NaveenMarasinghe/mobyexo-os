#ifndef __SYSCALL_EXIT__
#define __SYSCALL_EXIT__

#include <types.h>
#include <task.h>

void syscall_exit(uint8_t status);
int do_exit(task_t *t, uint8_t status);

#endif //__SYSCALL_EXIT__

