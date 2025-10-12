#include <x86_faults.h>
#include <interrupts.h>

void _dump_fault(uint32_t code, void *regs);
int _gp_fault_handler(void *dev, uint32_t code, void *regs); 
int _ss_fault_handler(void *dev, uint32_t code, void *regs); 
int _ud_fault_handler(void *dev, uint32_t code, void *regs); 
int _df_fault_handler(void *dev, uint32_t code, void *regs); 

void _dump_fault(uint32_t code, void *regs) {
    x86_64_regs_t *r = (x86_64_regs_t*)regs;
    printk("ERROR CODE: 0x%x\n", code);
    int cs=0, ds=0, ss=0;
    __asm__ __volatile__ (
        "mov %%cs, %%ax\n"
        "mov %%ds, %%bx\n"
        "mov %%ss, %%cx"
        :"=a"(cs), "=b"(ds), "=c"(ss)
        :
        :
    );
    printk("CS: 0x%x\n", cs);
    printk("DS: 0x%x\n", ds);
    printk("SS: 0x%x\n", ss);
    printk("RIP: 0x%x\n", r->ip);
    printk("RSP: 0x%x\n", r->sp);
    printk("RBP: 0x%x\n", r->bp);
    printk("RAX: 0x%x\n", r->ax);
    printk("RBX: 0x%x\n", r->bx);
    printk("RCX: 0x%x\n", r->cx);
    printk("RDX: 0x%x\n", r->dx);
    printk("RDI: 0x%x\n", r->di);
    printk("RSI: 0x%x\n", r->si);
}


int _gp_fault_handler(void *dev, uint32_t code, void *regs) { 
    printk("PANIC! GP\n");
    _dump_fault(code, regs);
    hcf();
    return 0;
}

int _ss_fault_handler(void *dev, uint32_t code, void *regs) { 
    printk("PANIC! SS\n");
    _dump_fault(code, regs);
    hcf();
    return 0;
}

int _ud_fault_handler(void *dev, uint32_t code, void *regs) { 
    printk("PANIC! UD\n");
    _dump_fault(code, regs);
    hcf();
    return 0;
}

int _df_fault_handler(void *dev, uint32_t code, void *regs) { 
    printk("PANIC! DF\n");
    _dump_fault(code, regs);
    hcf();
    return 0;
}

void setup_fault_handlers() {
    register_interrupt_handler(0x6, _ud_fault_handler, -1, NULL);
    register_interrupt_handler(0x8, _df_fault_handler, -1, NULL);
    register_interrupt_handler(0xc, _ss_fault_handler, -1, NULL);
    register_interrupt_handler(0xd, _gp_fault_handler, -1, NULL);
}


