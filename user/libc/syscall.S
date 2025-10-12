.section .text

.global syscall_sysenter
.global syscall_sysexit

syscall_sysenter:
    pushq %rbp
    pushq %rax
    pushq %rbx
    pushq %rcx
    pushq %rdx
    pushq %rsi
    pushq %rdi
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %r12
    pushq %r13
    pushq %r14
    pushq %r15
//rbx register holds the current location of the stack... kernel uses this value as the sysexit stack
    movq  %rsp, %rbx
    sysenter
 
syscall_sysexit:
    popq %r15
    popq %r14
    popq %r13
    popq %r12
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rdi
    popq %rsi
    popq %rdx
    popq %rcx
    popq %rbx
    //do not pop rax (next in stack). instead pop it into 
    //rbp and pop next value (rbp) into rbp overriding rax
    popq %rbp //rax stored in rbp
    popq %rbp //rbp stored in rbp
    retq

