#include <syscall_num.h>
#include <syscall_user.h>
#include <sysv/ucontext.h>

#define __sysexit__ ".sysexit"

//Place where we save registers before calling sysenter (kernel may destroy user values stored in registers)
//x86_64_regs_t __savd;

void signal_sysexit() {
    //rax is set to signal number
    //rbx is set to context (which will be used to construct ucontex_t object passed 
    //into signal handler.
    //lookup sigaction from signal table and invoke
    //then invoke syscall signal_return()
    extern struct sigaction acttbl[NR_SIGNALS];
    ucontext_t uc;
    sighandler_t h = NULL;
    int signum = 0;
    interrupt_context_t *int_ctx = NULL;
    __asm__ __volatile__ (
        ""
        : "=a"(signum), "=b"(int_ctx)
        :
        :
    );
    //Execute the handler.
    if (signum >= 0 && signum <= NR_SIGNALS) { 
        struct sigaction sa = acttbl[signum];
        if (sa.sa_flags & SA_SIGINFO) {
            if (sa.sa_sigaction) {
                uc.uc_link = NULL;
                uc.uc_stack = int_ctx->regs.sp;
                uc.uc_mcontext.intr_ctx = *int_ctx;
                sa.sa_sigaction(signum, NULL, (void*)&uc);
            }
        }
        else {
            if (sa.sa_handler)
                sa.sa_handler(signum);
        }
    }
    signal_return(signum);
}
//FOO TEST
DEFINE_SYSCALL(SYSCALL_FOO, 1, foo);
int foo(int foonum) {
    return EMIT_SYSENTER_SYSCALL_NAME(foo)(foonum);
}

//I/O Syscalls
DEFINE_SYSCALL(SYSCALL_READ, 3, read);
int read(int fd, void *buf, size_t count) {
    return EMIT_SYSENTER_SYSCALL_NAME(read)(fd, buf, count);
}

DEFINE_SYSCALL(SYSCALL_WRITE, 3, write);
int write(int fd, const void *buf, size_t count) {
    return EMIT_SYSENTER_SYSCALL_NAME(write)(fd, buf, count);
}

DEFINE_SYSCALL(SYSCALL_GETCHAR, 1, getchar);
int getchar(void) {
    return EMIT_SYSENTER_SYSCALL_NAME(getchar)(0);
}

//Process Management Syscalls
DEFINE_SYSCALL(SYSCALL_EXIT, 1, exit);
int exit(int code) {
    return EMIT_SYSENTER_SYSCALL_NAME(exit)(code);
}

DEFINE_SYSCALL(SYSCALL_SIGNAL_RETURN, 1, signal_return);
int signal_return(int signum) {
    return EMIT_SYSENTER_SYSCALL_NAME(signal_return)(0);
}

//POSIX Timer Syscalls
DEFINE_SYSCALL(SYSCALL_TIMER_CREATE, 3, timer_create);
int timer_create(clockid_t clockid, struct sigevent *sevp, timer_t *timerid) {
    return EMIT_SYSENTER_SYSCALL_NAME(timer_create)(clockid, sevp, timerid);
}

DEFINE_SYSCALL(SYSCALL_TIMER_GETTIME, 2, timer_gettime);
int timer_gettime(timer_t timerid, struct itimerspec *curr_value) {
    return EMIT_SYSENTER_SYSCALL_NAME(timer_gettime)(timerid, curr_value);
}

DEFINE_SYSCALL(SYSCALL_TIMER_SETTIME, 4, timer_settime);
int timer_settime(timer_t timerid, int flags, const struct itimerspec *new_value,
                  struct itimerspec *old_value) {
    return EMIT_SYSENTER_SYSCALL_NAME(timer_settime)(timerid, flags, 
                                                     new_value, old_value);
}

//SYSV syscalls
DEFINE_SYSCALL(SYSCALL_SYSV_SETCONTEXT, 1, setcontext);
int setcontext(const ucontext_t *ucp) {
    return EMIT_SYSENTER_SYSCALL_NAME(setcontext)(ucp);
}
