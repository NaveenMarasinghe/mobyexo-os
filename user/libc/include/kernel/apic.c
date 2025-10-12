#include <apic.h>
#include <ioapic.h>
#include <msr.h>
#include <cpuid.h>
#include <i8259.h>
#include <page.h>
#include <descr_tbls.h>
#include <interrupts.h>

extern  int32_t irq_vector[NR_INTERRUPTS];

volatile apic_reg_t *lapic_base_addr = (apic_reg_t*)APIC_PAGE_ADDR;
apic_t apic_obj;
addr_t apic_base_phy_addr;

int init_apic() {
    apic_t *apic = &apic_obj;
    extern cpuid_t cpuid_obj;
    int ret = 0;
    int isr_count = 0;
    if (!APIC_DETECTED(cpuid_obj)) {
	printk("APIC not found. Continue using i8259 PIC\n");
	ret = -1;
	goto out;
    }
    int_disable();
    shutdown_8259A();
    mask_all_8259A();
    uint64_t apic_base_msr = rdmsr(IA32_APIC_BASE_MSR);
    uint32_t max_phy_addr = GET_MAXPHYADDR(cpuid_obj);
    uint64_t addr_mask = ~(((uint64_t)(1UL << 12) - 1) | (~((uint64_t)(1UL << max_phy_addr) - 1)));
    apic->apic_base_addr = apic_base_msr & addr_mask;
    apic_base_phy_addr = apic->apic_base_addr;
    apic->apic_enabled = (apic_base_msr & (1UL << 11)) >> 11;
    apic->is_bsp = (apic_base_msr & (1UL << 8)) >> 8;


    //map lapic_base_addr to apic->apic_base_addr
    pml4_table_t *pml4 = (pml4_table_t*)(read_cr3() & ~(0xfff));
    int map_ret = map_page(pml4, ENTRY_RW | PAGE_CACHE_DISABLE, (addr_t)lapic_base_addr, apic->apic_base_addr);
    if (map_ret) {
        printk("Failed mapping apic_base_addr to %p\n", (addr_t)lapic_base_addr);
        ret = -1;
        goto out;
    }

    //Remap virtual memory at apic->apic_base_addr to physical memory at lapic_base_addr
    //to prevent wasting of physical page at lapic_base_addr
    map_ret = map_page(pml4, ENTRY_RW | PAGE_CACHE_DISABLE, (addr_t)apic->apic_base_addr, (addr_t)lapic_base_addr);
    if (map_ret) {
        printk("apic: Failed mapping Virt(%p) -> Phy(%p)\n", apic->apic_base_addr, lapic_base_addr);
        ret = -1;
        goto out;
    }

    apic->apic_base_addr = (addr_t)lapic_base_addr;
    apic->apic_regs = (apic_reg_t*)((addr_t)apic->apic_base_addr);
    if (x2APIC_DETECTED(cpuid_obj)) {
        //setup_x2APIC_mode(apic); 
        printk("x2APIC detected but we do not support. Using xAPIC instead.");
        setup_xAPIC_mode(apic); 
    }
    else {
        setup_xAPIC_mode(apic); 
    }
    printk("APIC ENABLED: %i\n", apic->apic_enabled);
    printk("APIC ID: 0x%x\n", apic->id);
    printk("APIC VERSION: 0x%x\n", apic->version);
    printk("APIC MAX LVT ENTRY: 0x%x\n", apic->max_lvt_entry);
out:
    int_enable();
    for (; isr_count<255; isr_count++) {
        eoi_8259A(irq_vector[isr_count]);
    }
    return ret;
}

void setup_xAPIC_mode(apic_t *apic) {
    //Set APIC id
    apic_reg_t *reg = APIC_READ_REG(apic, APIC_ID_REG);
    apic->id = (reg->data[0] & 0xff000000) >> 24;
    reg = APIC_READ_REG(apic, APIC_VER_REG);
    apic->version = reg->data[0] & 0xff;
    apic->max_lvt_entry = (reg->data[0] & 0x00ff0000) >> 16;
    //Set spurious interrupt vector register's 8th bit.
    //once done we will get interrupts here...
    reg = APIC_READ_REG(apic, APIC_SPUR_INT_VEC_REG);
    reg->data[0] |= 0x100;
}

void setup_x2APIC_mode(apic_t *apic) {
    return;
}

//NOTE: DO NOT ADD AS MODULE BECAUSE MEMORY IS NOT MAPPED
//UP TO APIC BASE_ADDR WHEN MODULES ARE BEING LOADED
//ADD_APIC_MODULE(apic, &apic_obj);

