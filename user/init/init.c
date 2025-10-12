#include <syscall_user.h>
#include <signal_user.h>
#include <posix/time.h>
#include <posix/signal.h>
#include <sysv/ucontext.h>
#include <scheduler.h>

void l1();
void l2();
void l3();

void segfault_handler(int sn) {
    foo(10);
    return;
}

void rtmin_handler(int sn) {
    foo(5);
}

void rtmin_sa_handler(int sig, siginfo_t *info, void *uc) {
    clockid_t clkid = CLOCK_MONOTONIC;
    struct timespec tspec;
    tspec.tv_sec = 0;
    tspec.tv_nsec = 500000000;

    ucontext_t *ucon = (ucontext_t*)uc;
    ucon->uc_mcontext.tspec = tspec;
    ucon->uc_mcontext.clk = clkid;
    setcontext(ucon);
}

void main() {

    /*signal(SIGSEGV, segfault_handler);
    struct sigaction act, oldact;
    act.sa_handler = NULL;
    act.sa_flags = SA_SIGINFO;
    act.sa_sigaction = rtmin_sa_handler;
    sigaction(SIGRTMIN, &act, &oldact);
    uint64_t ret = 0;

    clockid_t clkid = CLOCK_MONOTONIC;
    struct sigevent sev;
    sev.sigev_signo = 0;
    sev.sigev_notify = 0;
    timer_t tmr = 0;
    struct itimerspec itmr;
    struct itimerspec old_itmr;
    struct timespec tspec;


    for(int i=1; i<2; i++) {
        tspec.tv_sec = 0;
        tspec.tv_nsec = 1000000 * (i*5);

        itmr.it_interval = tspec; 
        itmr.it_value = tspec; 

        ret = timer_create(clkid, &sev, &tmr);
        if (!ret) {
            ret = timer_settime(tmr, 0, &itmr, &old_itmr);
        }
    }
    while(1);*/
    scheduler_create();
    scheduler_add_lambda(l1); 
    scheduler_add_lambda(l2); 
    scheduler_add_lambda(l3); 
    scheduler_start();
    while(1);
}

void l1() {
    while(1) {
        foo(1);
        for (uint64_t i=0; i<0xff; i++);
    }
}

void l2() {
    while(1) {
        foo(2);
        for (uint64_t i=0; i<0xff; i++);
    }
}

void l3() {
    while(1) {
        foo(3);
        for (uint64_t i=0; i<0xff; i++);
    }
}
