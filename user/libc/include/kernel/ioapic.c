#include <ioapic.h>
#include <acpi.h>
#include <page.h>

ioapic_t ioapic_obj;

int init_ioapic() {
    //Get the ioapic base addr from APIC MADT table and 
    //map it into new virtual memory address.
    //Then setup sturct __ioapic__ ioapic_obj;
    ioapic_obj.ioapic_base_addr = IOAPIC_PAGE_ADDR;
    extern acpi_t acpi_obj;
    struct __madt_rec__ *rec_list_item = NULL;
    int ret = 0;

    //TODO: Handle this for cases where there are more than 1
    //IOAPIC. Implementation below assumes ther will always be
    //just one IOAPIC.
    LIST_FOREACH(rec_list_item, &(MADT_IOAPIC_LIST(acpi_obj)), entry) {
        madt_ioapic_t *ioapic_madt = MADT_IOAPIC(rec_list_item->header);
        //map ioapic_madt->io_apic_addr to ioapic->ioapic_base_addr
        pml4_table_t *pml4 = (pml4_table_t*)(read_cr3() & ~(0xfff));
        int map_ret = map_page(pml4, ENTRY_RW | PAGE_CACHE_DISABLE, (addr_t)ioapic_obj.ioapic_base_addr, ioapic_madt->io_apic_addr);
        if (map_ret) {
            printk("Failed mapping ioapic_base_addr to %p\n", (addr_t)ioapic_obj.ioapic_base_addr);
            ret = -1;
            goto out; 
        }

        //Remap physical page at ioapic_obj.ioapic_base_addr to virtual at page ioapic_madt->io_apic_addr
        //to prevent waste of physcial page at ioapic_obj.ioapic_base_addr.
        map_ret = map_page(pml4, ENTRY_RW | PAGE_CACHE_DISABLE, (addr_t)ioapic_madt->io_apic_addr, (addr_t)ioapic_obj.ioapic_base_addr);
        if (map_ret) {
            printk("ioapic: Failed mapping Virt(%p) -> Phy(%p)\n", ioapic_madt->io_apic_addr, (addr_t)ioapic_obj.ioapic_base_addr);
            ret = -1;
            goto out; 
        }

        ioapic_obj.io_apic_id = ioapic_madt->io_apic_id;
        ioapic_obj.global_system_interrtup_base = ioapic_madt->global_sys_intr_base;
        
        break; //for the time being there is only 1 IOAPIC
    }
    uint32_t ioapic_ver = 0;
    uint32_t nr_redirs = 0;
    IOAPIC_READ(ioapic_obj, IOAPICVER_REG, ioapic_ver);
    ioapic_obj.version = ioapic_ver;
    
    IOAPIC_READ(ioapic_obj, IOAPICVER_REG, nr_redirs);
    ioapic_obj.nr_redir_entries = (nr_redirs >> 16) + 1;
out:
    return ret;
}

