#include <acpi.h>
#include <string.h>
#include <mem.h>
#include <malloc.h>

acpi_t acpi_obj;

addr_t __search_rsd_ptr(addr_t start, addr_t end);
uint8_t __sdt_header_checksum_valid(sdt_header_t *rsd);
uint8_t __rsd_checksum(rsdp_desc_t *rsd);
int __find_MADT();

addr_t __search_rsd_ptr(addr_t start, addr_t end) {
    start = start & ~(0xffff);
    size_t rsd_ptr_sig_len = strlen(RSDP_PTR_SIG);
    while (start <= end) {
        char* sig = (char*)(start);
        if (!strncmp(sig, RSDP_PTR_SIG, rsd_ptr_sig_len)) {
            return (addr_t)sig;
        }
        start += 16;
    }
    return 0;
}

uint8_t __rsd_checksum_valid(rsdp_desc_t *rsd) {
    int chk = 0;
    char *rsd_byte_array = (char*)rsd;
    for (int c=0; c < 20; c++) {
        chk += rsd_byte_array[c];
    }
    return (chk & 0xff) == 0;
}

uint8_t __sdt_header_checksum_valid(sdt_header_t *sdth) {
    int chk = 0;
    char *byte_array = (char*)sdth;
    for (uint32_t c=0; c < sdth->length; c++) {
        chk += byte_array[c];
    }
    return (chk & 0xff) == 0;
}

int init_acpi() {
    for (int i=0; i<NR_MADT_TYPES; i++) {
        LIST_INIT(&(acpi_obj.apic.madt_recs[i]));
    }
    addr_t rsd_ptr = __search_rsd_ptr(0x000E0000, 0x000FFFFF);
    rsdp_desc_t* rsdp = (rsdp_desc_t*)(rsd_ptr);
    if (!rsdp) {
        printk("ACPI RSDP was not found\n");
        return -1;
    }
    if (!__rsd_checksum_valid(rsdp)) {
        printk("ACPI: Bad RSDP checksum\n");
        return -1;
    }
    sdt_header_t *sdth = NULL;
    if (!rsdp->rev) {
        sdth = (sdt_header_t*)((addr_t)rsdp->rsdt_addr);
    }
    else {
        sdth = (sdt_header_t*)((addr_t)rsdp->xsdt_addr);
    }
    if (!__sdt_header_checksum_valid(sdth)) {
        printk("ACPI: Bad SDT header checksum\n");
        return -1;
    }

    acpi_obj.rsdp = rsdp;
    acpi_obj.sdt_start = sdth;

    //find MADT from the sdt we just discovered
    __find_MADT();
    return 0;
}

int __find_MADT() {
    sdt_header_t *sdth = acpi_obj.sdt_start;
    madt_rec_header_t *rec = NULL;
    madt_t *madt = NULL;
    addr_t max_addr = 0;
    int ret = 0;
    ssize_t nr_entries = (sdth->length - sizeof(sdt_header_t))/4;
    uint32_t *sdt_ptr_start = (uint32_t*)(sdth + 1); //Point to the first address outside sdt_heder
    sdt_header_t* sdt_ptr = NULL;
    for (off_t i=0; i<nr_entries; i++) {
        sdt_ptr = (sdt_header_t*)((addr_t)sdt_ptr_start[i]);
        if (!strncmp(sdt_ptr->signature, MADT_SIG, 4)) {
            goto load_recs;
        }
    }
    ret = -1;
    goto out;
load_recs:
    //Load MADT records into a list
    madt = (madt_t*)sdt_ptr;
    acpi_obj.apic.madt = madt;
    rec = (madt_rec_header_t*)(madt+1);
    max_addr = (addr_t)((madt_rec_header_t*)((addr_t)rec + (madt->madt_header.length - sizeof(madt_t))));
    struct __madt_rec__ *rec_list_item = NULL;
    while((addr_t)rec < max_addr) {
        rec_list_item = (struct __madt_rec__*)kmalloc(sizeof(struct __madt_rec__));
        rec_list_item->header = rec;
        switch (rec->type) {
            case 0:
                MADT_ADD_LAPIC(acpi_obj, rec_list_item);
                break;
            case 1:
                MADT_ADD_IOAPIC(acpi_obj, rec_list_item);
                break;
            case 2:
                MADT_ADD_INTR_SRC_OVERIDE(acpi_obj, rec_list_item);
                break;
            case 3:
                MADT_ADD_NMI_SRC(acpi_obj, rec_list_item);
                break;
            case 4:
                MADT_ADD_LAPIC_NMI(acpi_obj, rec_list_item);
                break;
            case 5:
                MADT_ADD_LAPIC_ADDR_OVERIDE(acpi_obj, rec_list_item);
                break;
            default:
                printk("Unknown type: %i [%i]\n", rec->type, rec->rec_len);
                //Type unknown
                //Ahem.. kfree is not implemented yet 
                //kfree(rec_list_item); 
                rec_list_item = NULL;
        }
        rec = (madt_rec_header_t*)((addr_t)rec + rec->rec_len);
    }
out:
    return ret;
}

int MADT_get_record(uint8_t irq, madt_intr_overrides_t *ovr) {
    struct __madt_rec__ *rec = NULL;
    madt_intr_overrides_t *ovr_itr = NULL;
    LIST_FOREACH(rec, &(acpi_obj.apic.madt_recs[INTR_SRC_OVERIDE_STRUCT]), entry) {
        ovr_itr = (madt_intr_overrides_t*)(rec->header + 1);
        if (ovr_itr->irq_source == irq) {
            *ovr = *ovr_itr;
            return 0;
        }
    }
    return -1;
}

