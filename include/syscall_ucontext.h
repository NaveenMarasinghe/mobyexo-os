#ifndef __SYSCALL_UCONTEXT_H__
#define __SYSCALL_UCONTEXT_H__

#include <sysv/ucontext.h>

int syscall_setcontext(const ucontext_t *ucp);


#endif //__SYSCALL_UCONTEXT_H__

