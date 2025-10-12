#include <syscall_num.h>
#define SYSCALL_STACK_SIZE 0x1000

.section .kernel_umem

.global _sysenter
_sysenter:
    cli
#if defined(__x86_64__)
    movq    $kernel_cr3,%r15
    movq    (%r15),%r15                 //switch page table
    movq    %r15,%cr3
    callq   ksysenter
#elif defined(__i386)
    nop
#else
    nop
#endif //__x86_64__


.global _sysexit
_sysexit:
#if defined(__x86_64__)
    movq    0x8(%rsp), %r15
    movq    0x10(%rsp), %rcx
    movq    0x18(%rsp), %rdx
    movq    %r15,%cr3
    sti
    #This byte sequence is following instruction rex.W sysexit
    #We have to do it our self as GCC sysexit is 0x0f35 (no rex.W prefix)
    .byte 0x48, 0x0f, 0x35
#elif defined(__i386)
    nop
#else
    nop
#endif //__x86_64__

.global _sig_sysexit
_sig_sysexit:
#if defined(__x86_64__)
    cli
    movq    0x8(%rsp), %r15
    movq    0x10(%rsp), %rcx
    movq    0x18(%rsp), %rdx
    movq    %r15,%cr3
    #This byte sequence is following instruction rex.W sysexit
    #We have to do it our self as GCC sysexit is 0x0f35 (no rex.W prefix)
    .byte 0x48, 0x0f, 0x35
#elif defined(__i386)
    nop
#else
    nop
#endif //__x86_64__
