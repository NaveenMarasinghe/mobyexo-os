#ifndef __SYSCALL_NUM_H__
#define __SYSCALL_NUM_H__

//Process control syscall IDs
#define SYSCALL_EXIT          0x0
#define SYSCALL_SIGNAL_RETURN 0x1
#define SYSCALL_EXEC          0x2

//I/O syscall IDs
#define SYSCALL_READ      0x10
#define SYSCALL_WRITE     0x11
#define SYSCALL_GETCHAR   0x12

//POSIX timer syscall IDs
#define SYSCALL_TIMER_CREATE   0x20
#define SYSCALL_TIMER_SETTIME  0x21
#define SYSCALL_TIMER_GETTIME  0x22

//SYSV sectcontext syscal IDs
#define SYSCALL_SYSV_SETCONTEXT 0x30


//Test syscall ID
#define SYSCALL_FOO           0x64

#endif //__SYSCALL_NUM_H__

