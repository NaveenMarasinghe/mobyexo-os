#ifndef __SYSCALL_EXEC_H__
#define __SYSCALL_EXEC_H__

#include <types.h>
#include <task.h>

// Program identifiers
#define PROG_INIT    0
#define PROG_SHELL   1
#define PROG_TESTIO  2

// Execute a different program (never returns)
void syscall_exec(uint32_t prog_id);

// Internal function to switch programs
int do_exec(uint32_t prog_id);

#endif //__SYSCALL_EXEC_H__
