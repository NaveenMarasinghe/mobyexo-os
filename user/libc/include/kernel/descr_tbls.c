#include <descr_tbls.h>
#include <interrupts.h>
#include <printk.h>
#include <memory/mem.h>
#include <msr.h>
#include <syscall.h>
#include <cpuid.h>

gdt_entry_t gdt_entries[7] __attribute__ ((aligned (4))) __section(".kernel_umem");
gdt_t gdt_desc;


idt32_t idt_desc;
idt32_entry_t idt_entries[IDT_ENTRIES_NR] __section(".kernel_umem");

tss32_t tss_32 __section(".kernel_umem");
tss64_t tss_64 __section(".kernel_umem");

uint8_t interrupt_stack[INTERRUPT_STACK_SIZE] __section(".kernel_umem");
uint8_t syscall_stack_bottom[SYSCALL_STACK_SIZE] __section(".kernel_umem");

/*
 * GDT64
 */
void  init_gdt64() {
    //This is NULL segment
    __set_gdt_gate__(&gdt_entries[0], 0x0, 0x0, 0x0, 0x0);
    //Kernel code segment
    __set_gdt_gate__(&gdt_entries[1], 0xfffff, 0x0, 0x9a, 0xa0);
    //Kernel data segment
    __set_gdt_gate__(&gdt_entries[2], 0xfffff, 0x0, 0x92, 0xa0);
    //User code segment
    __set_gdt_gate__(&gdt_entries[5], 0xfffff, 0x0, 0xfa, 0xa0);
    //User data segment
    __set_gdt_gate__(&gdt_entries[6], 0xfffff, 0x0, 0xf2, 0xa0);
    //All good now load this gdt to gdtr register
    __setup_gdt64__();

    uint64_t tss_base = (addr_t)(&tss_64);
    uint32_t tss_limit = sizeof(tss64_t);

    memset((char*)&tss_64, '\0', sizeof(tss64_t));
    tss_64.rsp[0] = (addr_t)interrupt_stack;
    tss64_entry_t *te = (tss64_entry_t*)&gdt_entries[3];
    __set_tss64_entry__(te, tss_limit, tss_base, 0xe9, 0x0);
    __load_tss__(REX_W_TSS | 0x3);
    __setup_fast_calls__();
    return;
}

void __setup_fast_calls__() {
#if defined(__x86_64__)
    extern cpuid_t cpuid_obj;
    extern void  _sysenter(void);
    if (SYSENTER_SUPPORTED(cpuid_obj)) {
        uint64_t kernel_cs = KERNEL_CS;
        wrmsr(IA32_SYSENTER_CS, (uint64_t)kernel_cs);
        wrmsr(IA32_SYSENTER_EIP, (uint64_t)(addr_t)_sysenter);
        wrmsr(IA32_SYSENTER_ESP, (uint64_t)(addr_t)(syscall_stack_bottom + SYSCALL_STACK_SIZE)); 
    }
#endif //__x86_64__
}

void __attribute__ ((noinline)) __setup_gdt64__() {
    gdt_desc.base = (addr_t)&gdt_entries;
    gdt_desc.limit = (sizeof(gdt_entry_t) * 7);// - 1;
    __asm__ __volatile__ (
	    "lgdt %0\n"	
	    :
	    :"m"(gdt_desc));
}

void __attribute__ ((noinline)) set_segment_regs() {
    __asm__ __volatile__ (
	    "mov %0, %%ax\n"
	    "mov %%ax, %%ds\n"
	    "mov %%ax, %%es\n"
	    "mov %%ax, %%fs\n"
	    "mov %%ax, %%gs\n"
	    "mov %%ax, %%ss"
            :
            :"i"(KERNEL_DS));
}

/*
 * GDT32
 */
#if defined(__i386)
void init_gdt32() {
    //This is NULL segment
    __set_gdt_gate__(&gdt_entries[0], 0x0, 0x0, 0x0, 0x0);
    //Kernel code segment
    __set_gdt_gate__(&gdt_entries[1], 0xfffff, 0x0, 0x9a, 0xc0);
    //Kernel data segment
    __set_gdt_gate__(&gdt_entries[2], 0xfffff, 0x0, 0x92, 0xc0);
    //User code segment
    __set_gdt_gate__(&gdt_entries[3], 0xfffff, 0x0, 0xfa, 0xc0);
    //User data segment
    __set_gdt_gate__(&gdt_entries[4], 0xfffff, 0x0, 0xf2, 0xc0);
    //All good now load this gdt to gdtr register
    __setup_gdt32__();
    //Now setup TSS and load it...
    
    uint32_t tss_base = (addr_t)(&tss_32);
    uint32_t tss_limit = sizeof(tss32_t);
    extern uint32_t stack_bottom;

    memset((char*)&tss_32, '\0', sizeof(tss32_t));
    tss_32.ss0 = KERNEL_DS;
    tss_32.esp0 = (addr_t)(&stack_bottom);
    __set_gdt_gate__(&gdt_entries[5], tss_limit, tss_base, 0xe9, 0x0);
    __load_tss__(TSS | 0x3);
    __setup_fast_calls__();
}

void __attribute__ ((noinline)) __setup_gdt32__() {
    gdt_desc.base = (addr_t)&gdt_entries;
    gdt_desc.limit = (sizeof(gdt_entry_t) * 6);
    __asm__ __volatile__ (
	    "lgdt %0\n"		
	    "mov %1, %%ax\n"
	    "mov %%ax, %%ds\n"
	    "mov %%ax, %%es\n"
	    "mov %%ax, %%fs\n"
	    "mov %%ax, %%gs\n"
	    "mov %%ax, %%ss\n"
	    "ljmp %2, $.done_setup_gdt\n"
	    ".done_setup_gdt: ret"
	    :
	    :"m"(gdt_desc), "i"(KERNEL_DS), "i"(KERNEL_CS));
}

/*
 * IDT32
 */
void init_idt32() {
    uint16_t isr_count;
    extern _isr __isr_tbl__[];
    for (isr_count = 0; isr_count < IDT_ENTRIES_NR; isr_count++) {
	uint8_t attr = (isr_count==0x80) ? 0xef : 0x8e;
	__set_idt32_gate__(&idt_entries[isr_count], KERNEL_CS, 
                           (addr_t)__isr_tbl__[isr_count], attr);
    }
    __setup_idt32__();
}

void __attribute__((noinline)) __setup_idt32__() {
    idt_desc.base = (addr_t)&idt_entries;
    idt_desc.limit = (sizeof(idt32_entry_t) * IDT_ENTRIES_NR) - 1;
    __asm__ __volatile__ (
	    "lidt %0"
	    :
	    :"m"(idt_desc));
}

void __set_idt32_gate__(idt32_entry_t *idt, uint16_t handler_cs, 
                        uint32_t handler_offset, uint8_t attr) {
    idt->handler_offset_low  =  (handler_offset & 0xffff);
    idt->handler_offset_high = ((handler_offset >> 16) & 0xffff);
    idt->attr = attr;
    idt->handler_cs = handler_cs;
    idt->reserved = 0x0;
}
#endif //__i386

void __set_gdt_gate__(gdt_entry_t *gdt, uint32_t limit, uint32_t base, 
                        uint8_t access, uint8_t flags) {
    gdt->limit_low = (limit & 0xffff);
    gdt->base_low  = (base  & 0xffff);
    gdt->base_mid  = (base >> 16) & 0xff;
    gdt->access    = access;
    gdt->flags     = ((limit >> 16) & 0x0f) | (flags & 0xf0);
    gdt->base_high = (base >> 24)  & 0xff;
}


void __attribute__((noinline)) __load_tss__(uint16_t idx) {
    __asm__ __volatile__ (
	    "mov %0, %%ax\n"
	    "ltr %%ax"
	    :
	    :"g"(idx));
}

void __set_tss64_entry__(tss64_entry_t *te, uint32_t limit, uint64_t base,
                           uint8_t access, uint8_t flags) {
    te->base_low  = (base  & 0xffff);
    te->base_mid_1  = (base >> 16) & 0xff;
    te->base_mid_2  = (base >> 24) & 0xff;
    te->base_high  = (base >> 32) & 0xffffffff;
    te->limit_low = (limit & 0xffff);
    te->access    = access;
    te->flags     = ((limit >> 16) & 0x0f) | (flags & 0xf0);
    te->zero = 0;
}


