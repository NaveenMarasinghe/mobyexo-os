#include <scheduler.h>
#include <signal.h>

scheduler_t sched;

void schedule() {
    //push current back to ready queue
    if (sched.current->state == LAMBDA_RUNNING) {
        sched.current->state = LAMBDA_READY;
        sched.ready_q[sched.rdy_t] = *sched.current;
        sched.rdy_t = (sched.rdy_t + 1)%SCHED_CAP;
    }
    sched.rdy_h = (sched.rdy_h + 1)%SCHED_CAP;
    sched.current = &(sched.ready_q[sched.rdy_h]);
    sched.current->state = LAMBDA_RUNNING;
    sched.current->ctx.uc_mcontext.tspec.tv_sec = 0;
    sched.current->ctx.uc_mcontext.tspec.tv_nsec = 50000000;
    sched.current->ctx.uc_mcontext.clk = CLOCK_MONOTONIC;
    sched.current->ctx.uc_mcontext.intr_ctx.ss = LAMBDA_SS;
    sched.current->ctx.uc_mcontext.intr_ctx.cs = LAMBDA_CS;
    sched.current->ctx.uc_mcontext.intr_ctx.cr3 = USER_CR3;
}

void sigrtmin_handler(int signum, siginfo_t *info, void *uc) {
    sched.current->ctx = *((ucontext_t*)uc);
    schedule();
    setcontext(&(sched.current->ctx));
}

int scheduler_create() {
    sched.next_lid = 0;
    sched.nr_lambdas = 0;
    sched.current = NULL;
    sched.rdy_h = 0;
    sched.rdy_t = 0;

    struct sigaction act, oldact;
    act.sa_handler = NULL;
    act.sa_flags = SA_SIGINFO;
    act.sa_sigaction = sigrtmin_handler;
    sigaction(SIGRTMIN, &act, &oldact);

    return 0;
}

int scheduler_start() {
    sched.current = &(sched.ready_q[sched.rdy_h]);
    sched.current->state = LAMBDA_RUNNING;
    if (sched.current->ctx.uc_mcontext.intr_ctx.regs.ip) {
        setcontext(&(sched.current->ctx));
    }
    return 0;
}

lid_t scheduler_add_lambda(func_t f) {

    if (sched.nr_lambdas >= SCHED_CAP) {
        return -1;
    }

    clockid_t clkid = CLOCK_MONOTONIC;
    struct timespec tspec;
    tspec.tv_sec = 0;
    tspec.tv_nsec = 50000000;
    lid_t new_lid = -1;
    int rdy_pos = sched.rdy_t;
    sched.rdy_t = (sched.rdy_t + 1)%SCHED_CAP;
    sched.ready_q[rdy_pos].func = f;
    sched.ready_q[rdy_pos].stack = sched.stacks[sched.next_lid] + 4095;
    sched.ready_q[rdy_pos].state = LAMBDA_READY;
    sched.ready_q[rdy_pos].lid = sched.next_lid;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.cs = LAMBDA_CS;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.ss = LAMBDA_SS;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.cr3 = USER_CR3;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.ip = (uint64_t)f;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.sp = (uint64_t)sched.ready_q[rdy_pos].stack;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.bp = (uint64_t)sched.ready_q[rdy_pos].stack;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.ax = 0;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.bx = 0;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.cx = 0;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.dx = 0;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.si = 0;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.di = 0;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.intr_ctx.regs.flags = 0x202;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.tspec = tspec;
    sched.ready_q[rdy_pos].ctx.uc_mcontext.clk = clkid;

    new_lid = sched.next_lid;
    sched.next_lid++;
    return new_lid;
}

