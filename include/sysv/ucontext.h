#ifndef __SYSV_UCONTEXT_H__
#define __SYSV_UCONTEXT_H__

#include <interrupts.h>
#include <posix/time.h>
#include <clocks.h>

struct mcontext_t;
typedef struct mcontext_t mcontext_t;
struct mcontext_t {
    interrupt_context_t intr_ctx;
    timespec_t tspec;
    clockid_t clk;
};

typedef void* stack_t;

struct ucontext_t;
typedef struct ucontext_t ucontext_t;
struct ucontext_t {
    ucontext_t *uc_link;       /*Pointer to the context that is resumed
                                 when this context returns.*/
    //sigset_t    uc_sigmask;  /*The set of signals that are blocked when this context is active.*/
    stack_t     uc_stack;      /*The stack used by this context.*/
    mcontext_t  uc_mcontext;   /*A machine-specific representation of the saved
                               context.*/
};

//get current context. 
int getcontext(ucontext_t *ucp);

//set current context to context described by ucp 
int setcontext(const ucontext_t *ucp);

//create a new context from context described by ucp. func points to a
//entry point of the newly created context
void makecontext(ucontext_t *ucp, void (*func)(), int argc, ...);

//swap currenct context with context described by ucp (saves old context in oucp)
int swapcontext(ucontext_t *oucp, ucontext_t *ucp);
#endif //__SYSV_UCONTEXT_H__

