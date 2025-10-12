#define __ASM__

#define SYSCALL_STACK_SIZE 0x1000

.section .kernel_umem
.global _setcontext

_setcontext:
    movq 0x98(%rdi), %rax  //ic.ss 
    movq %rax, %ds         //ic.ss -> ds
    movq %rax, %es         //ic.ss -> es 
    movq %rax, %fs         //ic.ss -> fs
    movq %rax, %gs         //ic.ss -> gs
    pushq %rax             //ic.ss on interrupt stack
    movq 0x08(%rdi), %rax  //ic.regs.sp on interrupt stack
    pushq %rax
    movq 0x48(%rdi), %rax  //ic.regs.flags on interrupt stack
    pushq %rax
    movq 0x90(%rdi), %rax  //ic.cs
    pushq %rax             //ic.cs on interrupt stack
    movq (%rdi), %rax      //ic.regs.ip
    pushq %rax             //ic.regs.ip on interrupt stack
    movq 0x10(%rdi), %rbp  //ic.regs.bp -> rbp
    movq 0x18(%rdi), %rax  //ic.regs.ax -> rax
    movq 0x20(%rdi), %rbx  //ic.regs.bx -> rbx
    movq 0x28(%rdi), %rcx  //ic.regs.cx -> rcx
    movq 0x30(%rdi), %rdx  //ic.regs.dx -> rdx
    movq 0x38(%rdi), %rsi  //ic.regs.si -> rsi
    // movq 0x40(%r15), %rdi  //ic.regs.di
    movq 0x50(%rdi), %r8   //ic.regs.r[0] -> r8
    movq 0x58(%rdi), %r9   //ic.regs.r[1] -> r9
    movq 0x60(%rdi), %r10  //ic.regs.r[2] -> r10
    movq 0x68(%rdi), %r11  //    ...
    movq 0x70(%rdi), %r12  //    ...
    movq 0x78(%rdi), %r13  //    ...
    movq 0x80(%rdi), %r14  //    ...
    movq 0x88(%rdi), %r15  //    ...
    pushq %rax
    movq 0xa0(%rdi), %rax  //ic.cr3
    movq %rax, %cr3
    popq %rax
    movq 0x40(%rdi), %rdi  //ic.regs.di -> rdi
    iretq


    
