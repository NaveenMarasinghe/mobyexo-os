#define __ASM__		//Always define __ASM__ if this is an ASM file

#include <boot.h>

.set	FLAGS, MULTIBOOT_HDR_ALIGN_4K | MULTIBOOT_MEM_INFO | MULTIBOOT_CMDLINE_INFO | MULTIBOOT_VIDEO_INFO
.set	CHECKSUM, -(MULTIBOOT_HEADER_MAGIC + FLAGS)

.section .multiboot
.global multiboot
multiboot:
    .align 4
    .long MULTIBOOT_HEADER_MAGIC
    .long FLAGS
    .long CHECKSUM
    .long 0x0
    .long 0x0
    .long 0x0
    .long 0x0
    .long 0x0
    .long EGA_TEXT_MODE
    .long VIDEO_WIDTH
    .long VIDEO_HEIGHT
    .long VIDEO_DEPTH
 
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
	movl	$stack_top, %esp
	movl	%esp, %ebp
	
	call kernel_main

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
	
