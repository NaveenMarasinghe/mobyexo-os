#include <printk.h>
#include <memory/page.h>
#include <sysv/ucontext.h>
#include <interrupts.h>
#include <util.h>
#include <clocks.h>
#include <timer.h>
#include <signal.h>

extern clock_t clocks[];

int _signal_context_switch(ktimer_handler_t *t);

int _signal_context_switch(ktimer_handler_t *t) {
    int ret = 0;
    signal_deliver(SIGRTMIN, KEXIT_SYSEXIT);
    return ret;
}

int syscall_setcontext(const ucontext_t *ucp) {
    time_t now_nsec = 0, next_nsec = 0, exp_nsec=0;
    uint64_t jiffies = 0;
    clock_t *clk = NULL; 
    timespec_t now;
    int ret=0;
    ucontext_t kucp;
    if (!copy_from_user((void*)(&kucp), (void*)ucp, sizeof(ucontext_t))) {
        printk("ERROR!\n");
        ret = -ENOMEM;
        goto out;
    }
             
    printk("-----SWITCH CONTEXT----\n");
    printk("CS: 0x%x\n", kucp.uc_mcontext.intr_ctx.cs);
    printk("SS: 0x%x\n", kucp.uc_mcontext.intr_ctx.ss);
    printk("RIP: 0x%x\n",kucp.uc_mcontext.intr_ctx.regs.ip);
    printk("RSP: 0x%x\n", kucp.uc_mcontext.intr_ctx.regs.sp);
    printk("RBP: 0x%x\n", kucp.uc_mcontext.intr_ctx.regs.bp);
    printk("RAX: 0x%x\n", kucp.uc_mcontext.intr_ctx.regs.ax);
    printk("RBX: 0x%x\n", kucp.uc_mcontext.intr_ctx.regs.bx);
    printk("RCX: 0x%x\n", kucp.uc_mcontext.intr_ctx.regs.cx);
    printk("RDX: 0x%x\n", kucp.uc_mcontext.intr_ctx.regs.dx);
    printk("RDI: 0x%x\n", kucp.uc_mcontext.intr_ctx.regs.di);
    printk("RSI: 0x%x\n", kucp.uc_mcontext.intr_ctx.regs.si);

    clk = &(clocks[kucp.uc_mcontext.clk]);
    if (clk->get_time(clk, &now)) {
        ret = -EINVAL;
        goto out;
    }
    
    if (kucp.uc_mcontext.tspec.tv_nsec > MAX_TV_NSEC) {
        ret = -EINVAL;
        goto out;
    }
    now_nsec = SEC2NSEC(now.tv_sec) + now.tv_nsec;  //now in nsecs
    next_nsec = SEC2NSEC(kucp.uc_mcontext.tspec.tv_sec) + kucp.uc_mcontext.tspec.tv_nsec;                                         //next in nsecs
    if (next_nsec == 0) {
        ret = -EINVAL;
        goto out;
    }
    //reject if requested timer needs to be expired in less than a jiffy
    if (next_nsec < JIFFIES2NSEC(1)) {
        ret = -EINVAL;
        goto out;
    }
    jiffies = NSEC2JIFFIES(next_nsec);
    ktimerid_t tid = ktimer_create(_signal_context_switch, jiffies, 0);
    if (tid < 0) {
        ret = -EINVAL;
        goto out;
    }
    _setcontext(&(kucp.uc_mcontext.intr_ctx));
out:
    return ret;
}

