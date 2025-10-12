.altmacro
.macro __generate_generic_isrs__ start,end,arch
.if (\arch == 32)
	.global __generic_isr__\start
	.type __generic_isr__\start, @function
	__generic_isr__\start:
		/*Push the bogus error code 0x0 into stack to normalize*/
		.if !(\start == 8 || (\start >= 10 && \start <= 14))
			pushl $0x0
		.endif
	
		/*Push the isr number into stack*/
		pushl $\start
		
		/*Push all general purpose registers in to stack*/
		pushl $0x0 /*flags, push 0 as we don't care*/
		pushl %edi
		pushl %esi
		pushl %edx
		pushl %ecx
		pushl %ebx
		pushl %eax
                pushl $0x0 /*bp, push 0 as we don't need callee to know it*/
                pushl $0x0 /*sp, push 0 as we don't need callee to know it*/
                pushl $0x0 /*ip, push 0 as we don't need callee to know it*/
	
		/*
	 	 * Call C isr handler top of the stack contains 
                 * a x86_reg_t pointer, then the ISR number and finally the 
                 * error code if it's ISR 8, 10, 11, 12, 13, or 14.
	 	 */
		call isr_handler
		
		/*Pop all general purpose registers from stack*/
		popl %eax /*ip, into eax will be over written by actual eax eventually*/
		popl %eax /*sp, into eax will be over written by actual eax eventually*/
		popl %eax /*bp, into eax will be over written by actual eax eventually*/
		popl %eax
		popl %ebx
		popl %ecx
		popl %edx
		popl %esi
		popl %edi
                addl $0x4, %esp /*flags, ignored*/

		/*
	 	 * Clear isr number and error code that we pushed
         	 */
		addl $0x8, %esp
		iret
	.ifgt \end-\start
		__generate_generic_isrs__ %(start +1),end,arch
	.endif
.else
        .section .kernel_umem
	.global __generic_isr__\start
	.type __generic_isr__\start, @function
	__generic_isr__\start:
		/*Push the bogus error code 0x0 into stack to normalize*/
		.if !(\start == 8 || (\start >= 10 && \start <= 14))
			pushq $0x0
		.endif
	
		/*Push the isr number into stack*/
                pushq $\start
		
                /*Push current cr3 into stack and update cr3 with kernel_cr3*/
                pushq %rax
                movq %cr3,%rax
                pushq %rax 
                movq $kernel_cr3,%rax
                movq (%rax),%rax
                movq %rax,%cr3
                xchgq (%rsp),%rax
                xchgq %rax,8(%rsp)
                addq $8,%rsp
	
		/*Push all general purpose registers in to stack*/
                pushq %r15
                pushq %r14
                pushq %r13
                pushq %r12
                pushq %r11
                pushq %r10
                pushq %r9
                pushq %r8
		pushq 104(%rsp)       /*flags*/
		pushq %rdi
		pushq %rsi
		pushq %rdx
		pushq %rcx
		pushq %rbx
		pushq %rax
                pushq %rbp           /*bp*/
                pushq 176(%rsp)      /*sp*/
                pushq 160(%rsp)      /*ip*/
                
		/*
	 	 * Call C isr handler top of the stack contains pointer 
                 * to a x86_64_reg_t pointer, then the ISR number and finally 
                 * the error code if it's ISR 8, 10, 11, 12, 13, or 14.
	 	 */
                movq %rsp, %rdi       /*regs*/
		movq 152(%rsp), %rsi  /*isr_num*/
		movq 160(%rsp), %rdx  /*err*/
                movq 176(%rsp), %rcx  /*cs*/
                movq 200(%rsp), %r8   /*ss*/
		movq 144(%rsp), %r9   /*cr3*/
		call isr_handler
	
		/*Pop all general purpose registers from stack*/
                addq $24, %rsp /*ip, sp, bp*/
		popq %rax
		popq %rbx
		popq %rcx
		popq %rdx
		popq %rsi
		popq %rdi
                addq $0x8, %rsp
                popq %r8
                popq %r9
                popq %r10
                popq %r11
                popq %r12
                popq %r13
                popq %r14
                popq %r15

                /* Restore cr3 */
                pushq %rax
                movq 8(%rsp), %rax
                movq %rax, %cr3
                popq %rax
                addq $8, %rsp 
		
                /*
	 	 * Clear isr number and error code that we pushed
         	 */
		addq $0x10, %rsp
		iretq
	.ifgt \end-\start
		__generate_generic_isrs__ %(start +1),end,arch
	.endif
.endif
.endm

.section .text
#if defined (__x86_64__)
__generate_generic_isrs__ 0,100,64
__generate_generic_isrs__ 101,201,64
__generate_generic_isrs__ 202,255,64
#elif defined(__i386)
__generate_generic_isrs__ 0,100,32
__generate_generic_isrs__ 101,201,32
__generate_generic_isrs__ 202,255,32
#else
#error "Can only be compiled for IA-32 or IA-32e modes"
#endif

