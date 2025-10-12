#ifndef __SIGNAL_H__
#define __SIGNAL_H__

#include <syscall.h>
#include <types.h>

#define SIG_DFL 0x01

#define NR_SIGNALS 255
#define SIGSEGV 0x01
#define SIGRTMIN 0x22
#define SIGRTMAX 0x40

void signal_ksysexit(uint16_t signum);

void signal_iret(uint16_t signum);

/*
 * signum: signal number
 * flags: KEXIT_IRET - signal is delivered from an interrupt handler. Dispatch via iret (signal_iret) to exit into user space.
          KEXIT_SYSEXIT - signal is not delivered from an interrupt handler. Dispatch via sysexit.
 */
int signal_deliver(uint16_t signum, uint16_t flags);

#endif //__SIGNAL_H__
