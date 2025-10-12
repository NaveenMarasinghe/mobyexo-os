#define __ASM__

.data
.global null_desc
.global kernel_cs
.global kernel_ds
.global gdtr
.align 8
null_desc:
    .quad 0            // null descriptor

kernel_cs:
    .short 0xffff       // limit low
    .short 0            // base low
    .byte 0             // base middle
    .byte 0x9a          // access
    .byte 0b11001111    // granularity
    .byte 0             // base high

kernel_ds:
    .short 0xffff       // limit low
    .short 0            // base low
    .byte 0             // base middle
    .byte 0x92          // access
    .byte 0b11001111    // granularity
    .byte 0             // base high

.align 4
gdtr:
    .short gdtr - null_desc - 1  // length of GDT
    .int   null_desc             // base of GDT


.text
.code16
.balign 4096             //should be page aligned 
.global _app_core_start
_app_core_start:
        .byte 0xea ; .word 1f, 0x0
1:
        mov %cs, %ax
        mov %ax, %ds
        
        cli

        mov $1, %ax
        lmsw %ax

        lgdt gdtr 

        ljmpl $0x8, $_pmode_start

.align 4
_pmode_start:
       movl $0x10, %eax
       mov %ax, %ds
       mov %ax, %es
       jmp _pmode_start
