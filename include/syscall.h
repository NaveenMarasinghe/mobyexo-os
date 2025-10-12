#ifndef SYSCALL_H
#define SYSCALL_H

#include <types.h>
#include <syscall_num.h>
#include <module.h>
#include <cpuid.h>
#include <msr.h>

//#define SYSCALL_STACK_SIZE 0x1000
#define NR_SYSCALLS 255

#define KEXIT_SYSEXIT     0x1
#define KEXIT_IRET        0x2
#define KEXIT_IRET_CTX    0x3

//Save all general purpose registers.
#if defined(__x86_64)
    //Clobber every r register or compiler will use one of them 
    //to store address of user_task->regs instead of ebp
    #define __SAVE_SYSCALL_REGS__(regs)                          \
        __asm__ __volatile__ (                                   \
            "\n"                                                 \
            : "=a"(regs.ax), "=b"(regs.bx), "=c"(regs.cx),       \
              "=d"(regs.dx), "=S"(regs.si), "=D"(regs.di)        \
            :                                                    \
            :                                                    \
        )                                                       
#else //__i386
    #define __SAVE_SYSCALL_REGS__(regs)                          \
        __asm__ __volatile__ (                                   \
            "nop\n"                                                 \
        )                                                       
#endif //__x86_64

//Restore all general purpose registers
#if defined(__x86_64)
    //Clobber every r register or compiler will use one of them 
    //to store address of user_task->regs instead of ebp
    #define __RESTORE_SYSCALL_REGS__(regs)                       \
        __asm__ __volatile__ (                                   \
            "\n"                                                 \
            :                                                    \
            : "a"(regs.ax), "b"(regs.bx), "c"(regs.cx),          \
              "d"(regs.dx), "S"(regs.si), "D"(regs.di)          \
            :                                                    \
        )
#else //__i386
    #define __RESTORE_SYSCALL_REGS__(regs)                       \
        __asm__ __volatile__ (                                   \
            "nop\n"                                                 \
        )
#endif //__x86_64


void ksysenter();
void ksysexit(void *regs);

int init_syscalls(const void*);

int syscall_handler(void *dev, uint32_t err, void *regs) __attribute__((optimize("-O0"))) ; 
int sysenter_syscall_handler(void *regs) __attribute__((optimize("-O0")));
void register_syscall_handler();

#define ADD_SYSCALL_MODULE(name)          \
    module_data_t name##_module_data = {  \
	"/sys/kernel/syscall",            \
	NULL,                             \
	init_syscalls                     \
    };                                    \
    ADD_MODULE(name, KINIT_GROUP_KSERVICES, KINIT_ORDER_FIFTH, &name##_module_data)

#endif //SYSCALL_H

