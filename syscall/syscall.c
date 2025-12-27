#include <syscall.h>
#include <task.h>
#include <printk.h>
#include <regs.h>
#include <descr_tbls.h>
#include <interrupts.h>
#include <memory/page.h>
#include <util.h>

/* Include decls of underlying kernel functions of syscalls */
#include <syscall_foo.h>
#include <syscall_exit.h>
#include <syscall_exec.h>
#include <syscall_signal_return.h>
#include <syscall_timer.h>
#include <syscall_ucontext.h>
#include <syscall_io.h>

void* syscall_tbl[NR_SYSCALLS];

#if defined(__i386)
task_t *user_task=NULL;
#endif //__i386

extern task_t *user_task;
extern uint64_t kernel_cr3;

/**
  * Read value from %eax and assign the address in syscall_tbl at that index to syscall_ptr
  * Push all the registers into stack.
  * call the newly initalized syscall_ptr variable
  */
int syscall_handler(void *dev, uint32_t err, void *regs) {
    dev = dev;
    err = err;
    int ret = 0;
#if defined(__x86_64)
    x86_64_regs_t *syscall_regs = (x86_64_regs_t*)regs;
#elif defined(__i386)
    x86_regs_t *syscall_regs = (x86_regs_t*)regs;
#endif //__x86_64
    if (syscall_regs->ax < 0 || syscall_regs->ax >= NR_SYSCALLS) {
	    printk("Invalid syscall number [%i]!\n", syscall_regs->ax);
        syscall_regs->ax = -1;
	    ret = -1;
        goto out;
    }
    //Since we do not know how many arguments are accepted by syscall push ebx,ecx,edx,esi,edi
    //in the reverse order.
#if defined(__x86_64__)
    printk("NOT IMPLEMENTED!\n");
    syscall_regs->ax = -1;
	ret = -1;
    goto out;
#elif defined(__i386__)
    uint32_t call_addr = (uint32_t)syscall_tbl[syscall_regs->ax];
    __asm__ __volatile__ (
	    "pushl %%edi\n"
	    "pushl %%esi\n"
	    "pushl %%edx\n"
	    "pushl %%ecx\n"
	    "pushl %%ebx\n"
	    "call *%%eax\n"
	    "popl %%ebx\n"
	    "popl %%ecx\n"
	    "popl %%edx\n"
	    "popl %%esi\n"
	    "popl %%edi\n"
	    : "=a"(syscall_regs->ax)
	    : "a"(call_addr), "D"(syscall_regs->di), "S"(syscall_regs->si), 
	      "d"(syscall_regs->dx), "c"(syscall_regs->cx), "b"(syscall_regs->bx)
	    :
	    );
#endif //__x86_64__
out:
    return ret;
}

int sysenter_syscall_handler(void *regs) {
    int ret = 0;
#if defined(__x86_64)
    x86_64_regs_t *syscall_regs = (x86_64_regs_t*)regs;
#elif defined(__i386)
    x86_regs_t *syscall_regs = (x86_regs_t*)regs;
#endif //__x86_64
    if (syscall_regs->ax < 0 || syscall_regs->ax >= NR_SYSCALLS) {
	    printk("Invalid syscall number [%i]!\n", syscall_regs->ax);
        syscall_regs->ax = -1;
	    ret = -1;
        goto out;
    }
    addr_t call_addr = (addr_t)syscall_tbl[syscall_regs->ax];
#if defined(__x86_64)
    __asm__ __volatile__ (
	    "pushq %%rdi\n"
	    "pushq %%rsi\n"
	    "pushq %%rdx\n"
	    "pushq %%rcx\n"
	    "callq *%%rax\n"
	    "popq %%rcx\n"
	    "popq %%rdx\n"
	    "popq %%rsi\n"
	    "popq %%rdi\n"
	    : "=a"(syscall_regs->ax)
	    : "a"(call_addr), "D"(syscall_regs->di), "S"(syscall_regs->si), 
	      "d"(syscall_regs->dx), "c"(syscall_regs->cx)
	    :
	    );
#elif defined(__i386)
    printk("NOT IMPLEMENTED!\n");
    syscall_regs->ax = -1;
	ret = -1;
    goto out;
#endif //__x86_64
out:
    return ret;
}

__section(".kernel_umem") void ksysenter() {
#if defined(__x86_64)
    x86_64_regs_t regs;
#else
    x86_regs_t regs;
#endif
    __SAVE_SYSCALL_REGS__(regs);
    sysenter_syscall_handler(&(regs));
    ksysexit(&regs);
}


__section(".kernel_umem") void ksysexit(void *_regs) {
    extern task_t *user_task;
#if defined(__x86_64)
    x86_64_regs_t *regs = (x86_64_regs_t*)_regs;
#else
    x86_regs_t *regs = (x86_regs_t*)_regs;
#endif
    __RESTORE_SYSCALL_REGS__((*regs));
    /* NOTE: rdx, rcx (edx and ecx in __i386) are destoryed here because
       sysexit uses them to store exit code address and exit stack address. 
       user space will have to save these before sysenter if they care!*/
    //NOTE: DO NOT REWRITE FOLLOWING INLINE ASM SNIPPET IN C,
    //GCC WILL ADD mov $0, %eax (DESTROY SYSCALL RETURN VALUE) 
    //JUST BEFORE CALLING _sysexit.
#if defined(__x86_64)
    __asm__ __volatile__(
        "pushq %0\n"
        "pushq %1\n"
        "pushq %2\n"
        "callq _sysexit\n"
	:
	: "m"(user_task->syscall_sysexit_addr), 
	  "m"(regs->bx), 
	  "m"(user_task->cr3)
	: "rax"
    );
#else
    return;
#endif //__x86_64
}

int init_syscalls(const void*  data) {
    printk("Initializing system calls...\n");
    data = data;

    //Initialize syscall table entries ot NULL
    for (int i=0; i<NR_SYSCALLS; i++)
	syscall_tbl[i] = NULL;

    //Add kernel functions to syscall table
    syscall_tbl[SYSCALL_EXIT] = syscall_exit;
    syscall_tbl[SYSCALL_EXEC] = syscall_exec;
    syscall_tbl[SYSCALL_SIGNAL_RETURN] = syscall_signal_return;
    syscall_tbl[SYSCALL_FOO] = foo;
    syscall_tbl[SYSCALL_READ] = syscall_read;
    syscall_tbl[SYSCALL_WRITE] = syscall_write;
    syscall_tbl[SYSCALL_GETCHAR] = syscall_getchar;
    syscall_tbl[SYSCALL_TIMER_CREATE] = syscall_timer_create;
    syscall_tbl[SYSCALL_TIMER_GETTIME] = syscall_timer_gettime;
    syscall_tbl[SYSCALL_TIMER_SETTIME] = syscall_timer_settime;
    syscall_tbl[SYSCALL_SYSV_SETCONTEXT] = syscall_setcontext;

    //Register the syscall interrupt handler
    register_syscall_handler();
    return 0;
}

void register_syscall_handler() {
    extern cpuid_t cpuid_obj;
    if (!SYSENTER_SUPPORTED(cpuid_obj)) {
        register_interrupt_handler(0x80, syscall_handler, -1, NULL);
    }
}

ADD_SYSCALL_MODULE(syscall);

