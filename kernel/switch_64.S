#include <switch_64.h>

/***********************************
* read only data
***********************************/
.section .rodata
.global switch_info
.global switch_info2
.global switch_info3
.global switch_info4
.global switch_info5
.global switch_err1

switch_info:
.asciz "Entering switch mode\n" 

switch_info2:
.asciz "Entering switch mode completed\n" 

switch_info3:
.asciz "CPUID support found\n" 

switch_info4:
.asciz "Long (64bit) mode support found\n" 

switch_info5:
.asciz "Long mode setup complete\n" 

switch_err1:
.asciz "Long (64bit) mode is not supported on this CPU\n" 

switch_err2:
.asciz "Long (64bit) mode probe not supported on this CPU\n" 

switch_test:
.asciz "[[[ %s ]]]\n"
/***********************************
* GDT for operation of 64 bit mode
*****************************/
# .global gdt_64
# .global gdt_64.pointer
# .align 4

# gdt_64:
# .quad 0 # NULL entry
#.code:
# .quad X86_64_GDT_SETTING
# gdt_64.pointer:
# .short .-gdt_64-1
# .quad 0

/***********************************
* page tables (zero initialized, bss)
***********************************/
.section ._page_tbs
.global p4
.global p3
.global p2
.global p1
.align 4096

# p4(PML4),p3(PDP),p2(PD),p1(PT) pg tables

# current setup :
# P4 - 1 entry used (511 unused)
# P3 - 1 entry used (511 unused)
# P2 - 512 entries used (512*2MB = 1G) 
# P1 - 0 used 
p4: .space 4096, 0
p3: .space 4096, 0
p2: .space 8192, 0
p1: .space 0, 0

# current setup :
# P4 - 1 entry used (511 unused)
# P3 - 1 entry used (511 unused)
# P2 - 512 entries used 
# P1 - 512x512 entries used 
# total sz : 512*512*4K = 1G
#.comm p4, 4096
#.comm p3, 4096
#.comm p2, 4096
#.comm p1, 0 * X86_64_PG_ENTRIES

/***********************************
* stores seg/address info for 
* farjump into stage-1 kernel
***********************************/
.section .data
.global long_kernel_start
.global segment
.align 4
long_kernel_start: .long 0x0
segment: .word 0x8

/***********************************
* Entry point for long mode switch
***********************************/
.section ._switch_long

.global switch_long

switch_long:
	# save task entry addr from prev stack to %eax
        pushl %ebp
        movl %esp, %ebp
	movl 8(%ebp), %eax
        movl $(long_kernel_start), %ebx
        movl %eax, (%ebx)
	call _setup_pages_2M
	call _enable_64_bit_submode
	call init_gdt64
	pushl $switch_info5
	call printk
        ljmp *long_kernel_start
.hang:
	hlt
	jmp .hang



/***********************************
* check for longmode
***********************************/

.global _check_longmode

_check_longmode:
        # first we check availablility of CPUID functions
	# CPUID is supported if EFLAGS 21 bit can be flpped
	# copy EFLAGS(0-31) via stack 
	pushfl
	popl %eax 
	# make copies of eflags 
	movl %eax,%ebx
	# flip 21st bit of eflags (eax)
	movl EFLAGS_ID_BIT, %eax
	xorl %ebx, %eax
	# push eax back to eflags via stack
	pushl %eax
	# stack value (eax) is now in eflags
	popfl
	# now read back value to eax
	# this is to check if bit is flipped(really)
	pushfl
	popl %eax 
	# now compare original (ebx) with current (eax)
	cmpl %eax, %ebx
	je .NO_cpuid
	pushl $switch_info3
	call printk
	popl %edx
	# At this point CPUID is supported
	# check if long mode is supported
	# we first need to test if cpuid extensions are available
	movl $CPUID_IF_EXT, %eax
	cpuid
	cmp $CPUID_IF_LONG, %eax  #check eax < Long code
	jb .NO_longmode_probe
	# eax >= 0x80000001
	movl $CPUID_IF_LONG, %eax
	cpuid
	test CPUID_OUT_LONG_BIT, %edx # test output bit 29 is set 
	# jz .NO_longmode# long mode not supported if bit 29 == 0 ; ZF = 0
	pushl $switch_info4
	call printk
	popl %edx
	ret
.NO_cpuid:	
	hlt
	jmp .NO_cpuid
.NO_longmode_probe:
	movl $switch_err2, (%esp)
	call printk
	hlt
	jmp .NO_longmode_probe
.NO_longmode:	
	movl $switch_err1, (%esp)
	call printk
	hlt
	jmp .NO_longmode


/***********************************
* setup paging
***********************************/

.global _setup_pages

.global _setup_pages_2M

_setup_pages:
	# disable old paging state
	# movl %cr0, %eax
	# andl $0x7FFFFFFF, %eax
	# movl %eax, %cr0
	# p4[0] = p3 OR 0x3
	movl $p3, %ebx
	orl $X86_64_PG_SETTING, %ebx
	movl %ebx, (p4)
	# p3[0] = p2 OR 0x3
	movl $p2, %ebx
	orl $X86_64_PG_SETTING, %ebx
	movl %ebx, (p3)
	# [P2 setup - loop start]
	# for i:0 to i < 512 ; (p2 +8*i) = (p1 + 4096*i) OR 0x3
	xorl %ecx, %ecx
	# prepare output var
	movl $p2, %edi
.loop_body1:
	movl $X86_64_PG_SZ, %eax
	# let ebx = i
	mull %ecx
	addl $p1, %eax
	xorl $X86_64_PG_SETTING, %eax 
	movl %eax, (%edi, %ecx, X86_64_PG_ENTRY_SZ)
	# loop check
	incl %ecx
	cmpl $X86_64_PG_ENTRIES, %ecx # ecx < 512 ?
	jb .loop_body1
	# [P1 Setup - loop start]
	# for j:0 to j < 512*512; *(p1+8*j) = 4096*j OR 0x3 = 0x1000*j
	# loop head start
	xorl %ecx, %ecx
	# prepare output var
	movl $p1, %edi
.loop_body2:
	movl $X86_64_PG_SZ, %eax
	mull %ecx
	xorl $0x3, %eax
	movl %eax, (%edi, %ecx, X86_64_PG_ENTRY_SZ)
	# loop check
	incl %ecx
	cmpl $0x40000, %ecx # ecx < 512*512 ?
	jb .loop_body2
	ret


_setup_pages_2M:
	# init 0th entry of PML4(P4) and PDP(P3)
	# p4[0] = p3 OR 0x3
	movl $p3, %ebx
	orl $X86_64_PG_SETTING, %ebx
	movl %ebx, (p4)
	# p3[0] = p2 OR 0x3
	movl $p2, %ebx
	orl $X86_64_PG_SETTING, %ebx
	movl %ebx, (p3)
	# [P2 setup - loop start]
	# for i:0 to i < 512 ; (p2 +8*i) = (2M*i) OR 0x3
	xorl %ecx, %ecx
	# prepare output var
	movl $p2, %edi
.map_p2:
	movl $X86_64_HUGE_PG_SZ, %eax
	# let ebx = i
	mull %ecx
	xorl $X86_64_HUGE_PG_SETTING, %eax 
	movl %eax, (%edi, %ecx, X86_64_PG_ENTRY_SZ)
	# loop check
	incl %ecx
	cmpl $X86_64_HUGE_PG_ENTRIES, %ecx # ecx < 512 ?
	jb .map_p2
	ret

/***********************************
* setup long mode
***********************************/

.global _enable_64_bit_submode

_enable_64_bit_submode:
	# set cr3 to p4 addr
	movl $p4, %eax
	movl %eax, %cr3
	# enable PAE bit (5) in cr4
	movl %cr4, %eax
	orl $CR4_PAE_BIT, %eax
	movl %eax, %cr4
	# set long mode
	movl $EFER_MSR_OP, %ecx # read EFER msr reg
	rdmsr
	orl $EFER_MSR_LM_BIT, %eax
	wrmsr
	# enable paging
	movl %cr0, %eax
	orl $CR0_PG_BIT, %eax
	movl %eax, %cr0
	ret

