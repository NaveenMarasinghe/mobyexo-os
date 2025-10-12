#ifndef __SYSCALL_USER_H__
#define __SYSCALL_USER_H__

#include <types.h>
#include <regs.h>
#include <interrupts.h>
#include <signal_user.h>
#include <posix/time.h>

void syscall_sysenter();
void syscall_sysexit();

#define __MAP_ARGS_0(T)
#define __MAP_ARGS_1(T) __MAP_ARGS_0(T) T p1
#define __MAP_ARGS_2(T) __MAP_ARGS_1(T), T p2
#define __MAP_ARGS_3(T) __MAP_ARGS_2(T), T p3
#define __MAP_ARGS_4(T) __MAP_ARGS_3(T), T p4

#define __MAP_REGS_0()
#define __MAP_REGS_1() __MAP_REGS_0() "D"(p1)
#define __MAP_REGS_2() __MAP_REGS_1(), "S"(p2)
#define __MAP_REGS_3() __MAP_REGS_2(), "d"(p3)
#define __MAP_REGS_4() __MAP_REGS_3(), "c"(p4)

#define MAP_ARGS(Type, c) __MAP_ARGS_##c(Type)
#define MAP_REGS(c) __MAP_REGS_##c()

#define EMIT_SYSCALL_NAME(name) \
    syscall_##name

#define EMIT_INT_SYSCALL_NAME(name)\
    int_syscall_##name

#define EMIT_SYSENTER_SYSCALL_NAME(name)\
    sysenter_syscall_##name

#if defined(__x86_64__)
#define ARG_TYPE int64_t
#elif defined(__i386__)
#define ARG_TYPE int32_t
#endif //__x86_64__

#define DECL_SYSCALL(argc, name) \
    int EMIT_INT_SYSCALL_NAME(name)(MAP_ARGS(ARG_TYPE, argc));\
    int EMIT_SYSENTER_SYSCALL_NAME(name)(MAP_ARGS(ARG_TYPE, argc)) 

#define DEFINE_SYSCALL(syscall_num, argc, name)             \
    int EMIT_INT_SYSCALL_NAME(name)(MAP_ARGS(ARG_TYPE, argc)) { \
	    int ret=0;                            \
            x86_64_regs_t __savd;                 \
	    __asm__ __volatile__ (                \
		    "int $0x80\n"                     \
		    : "=a"(ret)                       \
		    : "a"(syscall_num), MAP_REGS(argc) \
		    :);\
	    return ret;                           \
    }                                         \
    int EMIT_SYSENTER_SYSCALL_NAME(name)(MAP_ARGS(ARG_TYPE, argc)) { \
	    int ret=0;                            \
	    __asm__ __volatile__ (                \
                    "callq syscall_sysenter\n"    \
		    : "=a"(ret)                       \
		    : "a"(syscall_num),  MAP_REGS(argc)\
                    : );                           \
	    return ret;                           \
    }                                         \

//FOO TEST SYSCALL
DECL_SYSCALL(1, foo);
int foo(int);

//PROCESS MANAGEMENT SYSCALLS
DECL_SYSCALL(1, exit);
DECL_SYSCALL(0, signal_return);

/*
 * name: exit
 * description: exits program.
 * args:
 *      - status: program exit code/status.
 */
int exit(int status);

/*
 * name: signal_return
 * description: returns to kernel after hanlding the system call.
 * args:
 *      - signum: signal number of the handled signal.
 */
int signal_return(int signum);

//POSIX TIMER SYSCALLS
DECL_SYSCALL(3, timer_create);
DECL_SYSCALL(2, timer_gettime);
DECL_SYSCALL(4, timer_settime);

//SYSV SYSCALLS
DECL_SYSCALL(1, setcontext);

#endif //__SYSCALL_USER_H__

