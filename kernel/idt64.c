#include <descr_tbls.h>
#include <interrupts.h>

idt64_t idt64_desc;
idt64_entry_t idt64_entries[IDT_ENTRIES_NR] __section(".kernel_umem");


/*
 * IDT64
 */
void init_idt64() {
    uint16_t isr_count;
    extern _isr __isr_tbl__[];
    for (isr_count = 0; isr_count < IDT_ENTRIES_NR; isr_count++) {
	uint8_t attr = (isr_count==0x80) ? 0xef : 0x8e;
	__set_idt64_gate__(&idt64_entries[isr_count], KERNEL_CS, 
                           (addr_t)__isr_tbl__[isr_count], attr);
    }
    __setup_idt64__();
}


void __attribute__((noinline)) __setup_idt64__() {
    idt64_desc.base |= (addr_t)(&idt64_entries);
    idt64_desc.limit = (sizeof(idt64_entry_t) * IDT_ENTRIES_NR) - 1;
    __asm__ __volatile__ (
	    "lidt %0"
	    :
	    :"m"(idt64_desc));
}

void __set_idt64_gate__(idt64_entry_t *idt, uint16_t handler_cs, 
                        uint64_t handler_offset, uint8_t attr) {
    idt->offset_low  =  (handler_offset & 0xffff);
    idt->offset_middle = ((handler_offset >> 16) & 0xffff);
    idt->offset_high = ((handler_offset >> 32) & 0xffffffff);
    idt->attr = attr;
    idt->cs = handler_cs;
    idt->zero1 = 0x0;
    idt->zero2 = 0x0;
}

