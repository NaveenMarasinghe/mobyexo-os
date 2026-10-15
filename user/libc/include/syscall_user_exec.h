#ifndef __SYSCALL_USER_EXEC_H__
#define __SYSCALL_USER_EXEC_H__

#include <types.h>

// Program identifiers (must match kernel definitions)
#define PROG_INIT    0
#define PROG_SHELL   1
#define PROG_TESTIO  2

// Forward declaration for syscall wrapper
void syscall_sysenter();

// Execute a different program (never returns on success)
// This syscall will terminate the current program and load a new one
static inline int exec_program(uint32_t prog_id) {
    int ret = 0;
    
#if defined(__x86_64__)
    __asm__ __volatile__ (
        "callq syscall_sysenter\n"
        : "=a"(ret)
        : "a"(0x2), "D"((int64_t)prog_id)  // SYSCALL_EXEC=0x2, prog_id in rdi
        :
    );
#elif defined(__i386__)
    __asm__ __volatile__ (
        "int $0x80\n"
        : "=a"(ret)
        : "a"(0x2), "b"((int32_t)prog_id)  // SYSCALL_EXEC=0x2, prog_id in ebx
        :
    );
#endif
    
    return ret;
}

#endif //__SYSCALL_USER_EXEC_H__
