#define __ASM__		//Always define __ASM__ for ASM file

/*******************************************
 *	Allocate stack align 4 bytes.	   *
 *******************************************/
.section .bootstrap_stack, "aw", @nobits
.align 4
.global stack_bottom
stack_bottom:
.skip 16384
.global stack_top
stack_top:


/*******************************************
 * 	     KMem Start Mark.		   *
 *******************************************/
.section .kstart, "aw", @nobits
.global kstart
kstart:


/*******************************************
 * 	     DMA End Mark.		   *
 *******************************************/
.section .kdma_end, "aw", @nobits
.global kdma_end
kdma_end:

/*******************************************
 * 	     KMem End Mark.		   *
 *******************************************/
.section .kend, "aw", @nobits
.global kend
kend:


/****************************
 *	Text segment.	    *
 ****************************/
.section .text

.global _start

/********************************
 *	Enter the Kernel	*
 ********************************/
_start:
	# Setup stack for 64-bit mode
	leaq stack_top(%rip), %rsp
	movq %rsp, %rbp
	
        callq set_segment_regs
	callq kernel_main

	jmp .hang


/*******************************************
 *	  We are done. Time to hlt	   *
 *******************************************/

.hang:
	hlt
        jmp .hang

.ERROR:
	cli
	hlt
	
