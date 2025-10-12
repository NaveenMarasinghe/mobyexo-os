#include <interrupts.h>
#include <printk.h>
#include <i8259.h>
#include <regs.h>
#include <include/task.h>
#include <apic.h>
#include <mem.h>
#include <util.h>

__section(".kernel_umem") interrupt_context_t int_ctx;

/*Interrup Vector*/
interrupt_handler_t sys_interrupt_vector[NR_INTERRUPTS];
void* device_vector[NR_INTERRUPTS];
int32_t irq_vector[NR_INTERRUPTS];

#if defined(__i386)
void __attribute__((optimize("O0"))) isr_handler(x86_regs_t regs_t, uint32_t isr_num, uint32_t err, uint32_t cs, uint32_t ss, uint32_t cr3) {
    x86_regs_t *regs = &regs_t;
#else //__x86_64__
void __attribute__((optimize("O0"))) isr_handler(x86_64_regs_t *regs, uint64_t isr_num, uint64_t err, uint64_t cs, uint64_t ss, uint64_t cr3) {
#endif //__i386
#if defined(__x86_64__)
#endif //__x86_64__
    /*Get APIC EOI register*/
    extern apic_t apic_obj;
    apic_reg_t reg;
    int_ctx.regs = *regs;
    int_ctx.cs = cs;
    int_ctx.ss = ss;
    int_ctx.cr3 = cr3;
    if (isr_num < NR_INTERRUPTS && sys_interrupt_vector[isr_num]) {
        interrupt_handler_t h = sys_interrupt_vector[isr_num];
        void * dev = (device_vector[isr_num]);
        h(dev, err, (void*)regs);
	goto out;
    }
    printk("[Unhandled Interrupt] Interrupt Number: 0x%x Status: 0x%x IP: 0x%x\n", isr_num, err, regs->ip);
out:
#if defined(__x86_64__)
    if (apic_obj.apic_enabled) {
        //Set EOI
        reg.data[0] = 0;
        reg.data[1] = 0;
        reg.data[2] = 0;
        reg.data[3] = 0;
        APIC_WRITE_REG(&apic_obj, APIC_EOI_REG, reg);
    }
    else {
        if (irq_vector[isr_num] != -1)
            eoi_8259A(irq_vector[isr_num]);
    }
#endif //__x86_64__
    return;
}

void set_eoi() {
#if defined(__x86_64__)
    /*Get APIC EOI register*/
    extern apic_t apic_obj;
    apic_reg_t reg;
    if (apic_obj.apic_enabled) {
        //Set EOI
        reg.data[0] = 0;
        reg.data[1] = 0;
        reg.data[2] = 0;
        reg.data[3] = 0;
        APIC_WRITE_REG(&apic_obj, APIC_EOI_REG, reg);
    }
#endif //__x86_64__
}

void init_interrupt_vector() {
    int i=0;
    for (; i<NR_INTERRUPTS; i++) {
	sys_interrupt_vector[i] = NULL;
	device_vector[i] = NULL;
	irq_vector[i] = -1;
    }
}

int register_interrupt_handler(uint32_t int_num, interrupt_handler_t inth, uint32_t irq, void *dev) {
    if (int_num >= NR_INTERRUPTS) {
	printk("Invalid Interrupt [%i]\n", int_num);
	return -1;
    }
    if (sys_interrupt_vector[int_num]) {
	printk("Interrupt already registered [%i : %p]\n", int_num, sys_interrupt_vector[int_num]);
	return -1;
    }
    sys_interrupt_vector[int_num] = inth;
    device_vector[int_num] = dev;
    irq_vector[int_num] = irq;
    return 0; 
}

int unregister_interrupt_handler(uint32_t int_num) {
    if (int_num >= NR_INTERRUPTS) {
	printk("Invalid Interrupt [%i]\n", int_num);
	return -1;
    }
    sys_interrupt_vector[int_num] = NULL;
    device_vector[int_num] = NULL;
    irq_vector[int_num] = -1;
    return 0; 
}

