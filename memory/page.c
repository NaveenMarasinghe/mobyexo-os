#include <page.h>
#include <vmem_sys.h>
#include <util.h>
#include <memory/malloc.h>
#include <printk.h>
#include <task.h>
#include <signal.h>
#include <regs.h>

extern vmem_t *vmem_pg_allocator;

int page_fault_handler(void *dev, uint32_t code, void *regs) {
    extern task_t *user_task;
    uint64_t vaddr = 0;
    pml4_table_t *pml4 = (pml4_table_t*)(read_cr3() & 0xfff);
    int map_ret = 0;
    addr_t pgaddr = 0;
    x86_64_regs_t *_regs = (x86_64_regs_t*)regs;
    printk(">>>>> 0x%x\n", _regs->ip);
    __asm__ __volatile__ (
        "movq %%cr2, %0"
        :"=g"(vaddr)
        :);
    if (code & PG_USER) {
        printk("USER | ");
        if (code & 0x1) {
            //Present
            printk("PROTECTION VIOLATION | ");
            if (code & 0x2)
                printk("WRITE | ");
            else
                printk("READ | ");
            if (code & 0x8)
                printk("RESERVED WRITE | ");
            if (code & 0x10)
                printk("INSTRUCTION FETCH | ");
            printk("at address [%p]\n", vaddr);
            //deliver segfault
            signal_deliver(SIGSEGV, KEXIT_IRET);
        }
        else {
            //Not present
            if (code & 0x2)
                printk("WRITE | ");
            else
                printk("READ | ");
            if (code & 0x8)
                printk("RESERVED WRITE | ");
            if (code & 0x10)
                printk("INSTRUCTION FETCH | ");
            printk("at address [%p]\n", vaddr);
            if (user_task->pg_flags & PG_ID_MAPPED) {
                //identity map this address.
                map_ret = id_map_range(pml4, vaddr, 1, ENTRY_RW | ENTRY_USER);
            }
            else {
                //map a page to this vaddr
                pgaddr = (addr_t)vmem_alloc(vmem_pg_allocator, 1, VM_BESTFIT);
                if (!pgaddr) {
                    //page allocator failed
                    printk("PANIC! Failed allocating page for the mapping\n");
                    hcf();
                }
                map_ret = map_page(pml4, ENTRY_RW|ENTRY_USER, vaddr, pgaddr);
            }
            if (map_ret) {
                printk("PANIC! Failed mapping physical addr [%p] to virtual addr [%p]\n", pgaddr, vaddr);
                _dump_fault(code, regs);
                //OOM killer
                hcf();
            }
        }
    }
    else {
        //Always fully identity mapped, consider any fault
        //as a kernel panic.
        printk("PANIC! ");
        if (code & 0x1) {
            printk("Kernel caused a protection violation ");
        }
        if (code & 0x2)
            printk("writing ");
        else
            printk("reading ");
        if (code & 0x8)
            printk("doing a reserved write ");
        if (code & 0x10)
            printk("fetching an instruction ");
        printk("at address [%p] IP=%p\n", vaddr, _regs->ip);
        hcf();
    }
    addr_t x = get_phyaddr(pml4, vaddr);
    printk("PHYADDR: %p\n", x);
    return 0;
}

pd_table_t* create_pd_table(uint8_t mode) {
    pd_table_t *pd = (pd_table_t*)kmalloc(4096);
    if (!pd)
        goto out;
    //Initialize entries.
    uint64_t flags = mode | HUGE_PAGE_PD;
    for (int i=0; i<PG_TABLE_NR_ENTRIES; i++) {
        pd->entries[i] = flags;
    }
out:
    return pd;
}

pdptr_table_t* create_pdptr_table(uint8_t mode) {
    pdptr_table_t *pdptr = (pdptr_table_t*)kmalloc(4096);
    if (!pdptr)
        goto out;
    //Initialize entries.
    uint64_t flags = mode;
    for (int i=0; i<PG_TABLE_NR_ENTRIES; i++) {
        pdptr->entries[i] |= flags;
    }
    //First entry can cover 1GB. Beyond that we will
    //map on page fault
    pd_table_t *pd = create_pd_table(mode);
    if (!pd) {
        //free(pdptr); //TODO: Please implement free side of allocators
        pdptr = NULL;
        goto out;
    }
    pdptr->entries[0] |= (uint64_t)pd;
out:
    return pdptr;
}

pml4_table_t* create_page_table(uint8_t mode) {
    pml4_table_t *pml4 = (pml4_table_t*)kmalloc(4096);
    if (!pml4)
        goto out;
    //Initialize pml4 entries.
    for (int i=0; i<PG_TABLE_NR_ENTRIES; i++) {
        pml4->entries[i] = 0;
    }
    //First entry is just enought to cover 512GB
    //512GB+ will be added if a page fault happens
    uint64_t flags = ENTRY_PRESENT | mode;
    pdptr_table_t *pdptr = create_pdptr_table(mode);
    if (!pdptr) {
        //free(pml4); //TODO: Please implement free side of allocators
        pml4 = NULL;
        goto out;
    }
    pml4->entries[0] = flags | (uint64_t)pdptr;
out:
    return pml4;
}

int id_map_range(pml4_table_t *pml4, addr_t start, size_t pages, 
                 uint8_t flags) {
    int ret = 0;
    if (!pml4 || !pages) {
        ret = -EINVAL;
        goto out;
    }
    for (size_t i=0; i<pages; i++) {
        addr_t map_addr = start + (i*PAGE_SIZE);
        if (map_page(pml4, flags, map_addr, map_addr)) {
            ret = -EINVAL;
            goto out;
        }
    }
    flush_tlb();
out:
    return ret; 
}
 

int map_range(pml4_table_t *pml4, addr_t vstart, addr_t pstart, size_t pages, 
                 uint8_t flags) {
    int ret = 0;
    if (!pml4 || !pages) {
        ret = -EINVAL;
        goto out;
    }
    for (size_t i=0; i<pages; i++) {
        addr_t vaddr = vstart + (i*PAGE_SIZE);
        addr_t paddr = pstart + (i*PAGE_SIZE);
        if (map_page(pml4, flags, vaddr, paddr)) {
            ret = -EINVAL;
            goto out;
        }
    }
    flush_tlb();
out:
    return ret; 
}

/*
 * Map a physical page to the given virtual address.
 */
int map_page(pml4_table_t *pml4, uint64_t flags, addr_t vaddr, addr_t paddr) {
    int ret = 0;
    if (!pml4) {
        ret = -EINVAL;
        goto out;
    }
    uint64_t pml4_entry = 0;
    uint64_t pdptr_entry = 0;
    if ((vaddr & HUGE_PAGE_MASK) || (paddr & HUGE_PAGE_MASK)) {
        ret = -EINVAL;
        goto out;
    }
    if (!(pml4_entry = (pml4->entries[PML4_OFFSET(vaddr)] & ~(0xfff)))) {
        //Add a page directory pointer table
        pdptr_table_t *pdptr = create_pdptr_table(flags);
        if (!pdptr) {
            ret = -EINVAL;
            goto err;
        }
        pml4->entries[PML4_OFFSET(vaddr)] = (addr_t)pdptr | flags | ENTRY_PRESENT; 
        pml4_entry = pml4->entries[PML4_OFFSET(vaddr)];
    }
    pml4->entries[PML4_OFFSET(vaddr)] |= (flags | ENTRY_PRESENT);
    pdptr_table_t *pdptr = (pdptr_table_t*)(addr_t)(pml4_entry & ~(0xfff));
    if (!(pdptr_entry = (pdptr->entries[PDPTR_OFFSET(vaddr)] & ~(0xfff)))) {
        //Add a page directory table
        pd_table_t *pd = create_pd_table(flags);
        if (!pd) {
            ret = -EINVAL;
            goto err;
        }
        pdptr->entries[PDPTR_OFFSET(vaddr)] = ((addr_t)pd) | flags;// | ENTRY_PRESENT;
        pdptr_entry = pdptr->entries[PDPTR_OFFSET(vaddr)];
    }
    pdptr->entries[PDPTR_OFFSET(vaddr)] |= (flags | ENTRY_PRESENT);
    pd_table_t *pd = (pd_table_t*)((addr_t)(pdptr_entry & ~(0xfff)));
    //Set flags and set paddr
    pd->entries[PD_OFFSET(vaddr)] &= ~(ENTRY_RW | ENTRY_USER);
    pd->entries[PD_OFFSET(vaddr)] &= HUGE_PAGE_MASK;
    pd->entries[PD_OFFSET(vaddr)] |= (flags | paddr | ENTRY_PRESENT);
    flush_tlb_page(vaddr);
out:
    return ret;
err:
    //TODO: cleanup pdptr, pd
    return ret;
}

/*
 * Discard mapping between a virtual and physical page.
 */
int unmap_page(pml4_table_t *pml4, addr_t vaddr) {
    int ret = 0;
    if (!pml4) {
        ret = -EINVAL;
        goto out;
    }
    uint64_t pml4_entry = 0;
    uint64_t pdptr_entry = 0;
    uint64_t paddr = 0;
    if (!(pml4_entry = (pml4->entries[PML4_OFFSET(vaddr)] & ~(0xfff)))) {
        ret = -EINVAL;
        goto err;
    }
    pdptr_table_t *pdptr = (pdptr_table_t*)(addr_t)(pml4_entry & ~(0xfff));
    if (!(pdptr_entry = (pdptr->entries[PDPTR_OFFSET(vaddr)] & ~(0xfff)))) {
        ret = -EINVAL;
        goto err;
    }
    pd_table_t *pd = (pd_table_t*)((addr_t)(pdptr_entry & ~(0xfff)));
    paddr = pd->entries[PD_OFFSET(vaddr)] & ~(HUGE_PAGE_MASK);
    pd->entries[PD_OFFSET(vaddr)] &= ~(ENTRY_PRESENT | paddr);
    flush_tlb_page(vaddr);
out:
    return ret;
err:
    //TODO: cleanup pdptr, pd
    return ret;
}


//TODO: MULTI PAGE COPY
size_t copy_from_user(void *dst, void* src, size_t size) {
    extern task_t *user_task;
    size_t ret = size;
    pml4_table_t *curr_pml4 = (pml4_table_t*)(read_cr3() & ~(0xfff));
    addr_t new_addr = 0;
    pml4_table_t *pml4 = (pml4_table_t*)(user_task->cr3 & ~(0xfff));
    addr_t phyaddr = get_phyaddr(pml4, (addr_t)src); 
    if (map_page(curr_pml4, ENTRY_RW, USER_COPY_PAGE_ADDR, phyaddr & (~HUGE_PAGE_MASK))) { 
        ret = 0;
        goto out;
    }
    new_addr = ((addr_t)src & HUGE_PAGE_MASK) | USER_COPY_PAGE_ADDR;
    memcpy((void*)dst, (char*)new_addr, size);
    map_page(curr_pml4, ENTRY_RW, USER_COPY_PAGE_ADDR, PURGATORY_PAGE_ADDR);
out:
    return ret;
}

//TODO: MULTI PAGE COPY
size_t copy_to_user(void *dst, void* src, size_t size) {
    extern task_t *user_task;
    size_t ret = size;
    pml4_table_t *curr_pml4 = (pml4_table_t*)(read_cr3() & ~(0xfff));
    addr_t new_addr = 0;
    pml4_table_t *pml4 = (pml4_table_t*)(user_task->cr3 & ~(0xfff));
    addr_t phyaddr = get_phyaddr(pml4, (addr_t)dst); 
    if (map_page(curr_pml4, ENTRY_RW, USER_COPY_PAGE_ADDR, phyaddr & (~HUGE_PAGE_MASK))) { 
        ret = 0;
        goto out;
    }
    new_addr = ((addr_t)dst & HUGE_PAGE_MASK) | USER_COPY_PAGE_ADDR;
    memcpy((void*)new_addr, (char*)src, size);
    map_page(curr_pml4, ENTRY_RW, USER_COPY_PAGE_ADDR, PURGATORY_PAGE_ADDR);
out:
    return ret;
}
