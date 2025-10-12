#include <signal.h>
#include <task.h>
#include <regs.h>
#include <interrupts.h>

extern task_t *user_task;
extern interrupt_context_t int_ctx;

extern uint64_t cs;
extern uint64_t ds;

void __section(".kernel_umem") signal_ksysexit(uint16_t signum) {
    __asm__ __volatile__ (
        "pushq %2\n"
        "pushq %3\n"
        "pushq %4\n"
#if defined(__x86_64__)
        "callq _sig_sysexit\n"
#elif defined(__i386)
        "call _sig_sysexit\n"
#else
	"nop\n"
#endif //__x86_64__
        :
        :"a"(signum), "b"(&int_ctx), "m"(user_task->signal_sysexit_addr), "m"(user_task->signal_sysexit_stack), "m"(user_task->cr3)
	:
    );
}

//TODO: Move this to a pure asm function in a .S file. GCC screws up inline asm.
void __section(".kernel_umem") signal_iret(uint16_t signum) {
    #if defined(__i386)
    __asm__ __volatile__ (
        "cli\n"
        "pushl %0\n"
        "pushl %3\n"
        "pushf\n"
        "popl %%eax\n"
        "or $0x200, %%eax\n"
        "pushl %%eax\n"
        "pushl %1\n"
        "pushl %2\n"
        "movl %4, %%eax\n"

	"pushl %%eax\n"
	"movl %5, %%eax\n"
	"movl %%eax, %%cr3\n"
	"popl %%eax\n"

        "iret"
        :
        :"m"(ds), "m"(cs), "m"(user_task->signal_sysexit_addr), "m"(user_task->signal_sysexit_stack), "m"(signum),
	 "m"(user_task->cr3)
        :);
    #elif defined(__x86_64__)
    __asm__ __volatile__ (
        "cli\n"
        "movq %4, %%rdi\n" /*gcc saves %rdi (signum arg) on -0x4(%%rsp) but when %4 (signum) in constraint list loaded 
                             into %%rax it loads it from -0x4(%%rsp) which is wrong because  %%rsp has changed at this 
                             point due to multiple pushes/pops leading to a bad value on %%rax. Therefore save %%rdi
                             asap and mark it as clobbered and load %%rax from %%rdi later*/
        "pushq %0\n"
        "pushq %3\n"
        "pushfq\n"
        "popq %%rax\n"
        "orq $0x200, %%rax\n"
        "pushq %%rax\n"
        "pushq %1\n"
        "pushq %2\n"
	"movq %%rdi, %%rax\n"
	"pushq %%rax\n"
	"movq %5, %%rax\n"
	"movq %%rax, %%cr3\n"
	"popq %%rax\n"

        "iretq"
        :
        :"m"(ds), "m"(cs), "m"(user_task->signal_sysexit_addr), "m"(user_task->signal_sysexit_stack), "m"(signum),
	 "m"(user_task->cr3)
        :"rax", "rdi");
    #endif
}

void __section(".kernel_umem") resume_after_signal_iret() {
    //This function mimics the actual iret of the interrupt that caused 
    //this signal. Therefore we have to send EOI (End of Interrupt) and 
    //interrupt stack frame before calling iretq.
    extern interrupt_context_t int_ctx;
    #if defined(__i386)
    __asm__ __volatile__ (
        "cli\n"
        "pushl %0\n"
        "pushl %3\n"
        "pushl %4\n"
        "popl %%eax\n"
        "or $0x200, %%eax\n"
        "pushl %%eax\n"
        "pushl %1\n"
        "pushl %2\n"

	"pushl %%eax\n"
	"movl %5, %%eax\n"
	"movl %%eax, %%cr3\n"
	"popl %%eax\n"
        "iret"
        :
        :"m"(int_ctx.ss), "m"(int_ctx.cs), "m"(int_ctx.regs.ip), "m"(int_ctx.regs.sp), "m"(int_ctx.flags),
	 "m"(int_ctx.cr3)
        :);
    #elif defined(__x86_64__)
    __asm__ __volatile__ (
        "cli\n"
        "callq set_eoi\n"
        "pushq %0\n"
        "pushq %3\n"
        "pushq %4\n"
        "popq %%rax\n"
        "orq $0x200, %%rax\n"
        "pushq %%rax\n"
        "pushq %1\n"
        "pushq %2\n"

	"pushq %%rax\n"
	"movq %5, %%rax\n"
	"movq %%rax, %%cr3\n"

        "movq %6, %%rbp\n"
        "movq %7, %%rax\n"
        "movq %8, %%rbx\n"
        "movq %9, %%rcx\n"
        "movq %10, %%rdx\n"
        "movq %11, %%rsi\n"
        "movq %12, %%rdi\n"

        "movq %13, %%rax\n"
        "movq (%%rax), %%r8\n"
        "movq 0x8(%%rax), %%r9\n"
        "movq 0x10(%%rax), %%r10\n"
        "movq 0x18(%%rax), %%r11\n"
        "movq 0x20(%%rax), %%r12\n"
        "movq 0x28(%%rax), %%r13\n"
        "movq 0x30(%%rax), %%r14\n"
        "movq 0x38(%%rax), %%r15\n"

	"popq %%rax\n"
        "iretq"
        :
        :"m"(int_ctx.ss), "m"(int_ctx.cs), "m"(int_ctx.regs.ip), "m"(int_ctx.regs.sp), "m"(int_ctx.regs.flags), 
	 "m"(int_ctx.cr3),
         "m"(int_ctx.regs.bp),"m"(int_ctx.regs.ax),"m"(int_ctx.regs.bx),"m"(int_ctx.regs.cx),
         "m"(int_ctx.regs.dx),"m"(int_ctx.regs.si),"m"(int_ctx.regs.di),"m"(int_ctx.regs.r)
        :"rax");
    #endif
}
int signal_deliver(uint16_t signum, uint16_t flags) {
    user_task->pending_signal = signum;
    if (flags & KEXIT_IRET) {
        signal_iret(signum);
    }
    else if (flags & KEXIT_SYSEXIT) {
        signal_ksysexit(signum);
    }
    else {
        //flags not set. use iret return
        signal_iret(signum);
    }
    return 0;
}

