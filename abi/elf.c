#include <elf.h>
#include <printk.h>
#include <memory/vmem_sys.h>

extern vmem_t *vmem_pg_allocator;

void elf32_iterate_phdr(elf32_header_t *hdr, elf32_prog_header_t *phdr) {
    elf32_half_t count = 0;
    for (; count < hdr->e_phnum; count++) {
        printk("//--------------------------\n");
        printk("Prog Header Type   : 0x%x\n", phdr[count].p_type);
        printk("Prog Header Flags  : 0x%x\n", phdr[count].p_flags);
        printk("Segment offset     : 0x%x\n", phdr[count].p_offset);
        printk("Segment virt addr  : 0x%x\n", phdr[count].p_vaddr);
        printk("Segment file size  : 0x%x B\n", phdr[count].p_filesz);
        printk("Segment memory size: 0x%x B\n", phdr[count].p_memsz);
        printk("--------------------------//\n");
    } 
}

int elf32_load(void *mem, elf32_header_t *hdr, elf32_prog_header_t *phdr, 
                  task_t *task, uint8_t flags) {
    elf32_half_t count = 0;
    int page_count = 0;
    int seg_list_count = 0;
    uint64_t page_mask = PAGE_SIZE - 1;
    if (!task) {
        printk("Not a valid task!");
        return -EINVAL;
    } 
    for (; count < hdr->e_phnum; count++) {
        if (phdr[count].p_type != PT_LOAD) {
            continue;
        }
        /*********************************************************
         * phdr[count].p_memsz = P + (PAGE_SIZE * (N-PAGES)) + Q *
         * +-------------+------/\/\-----+-------------+         *
         * | PADDING | P |     N-PAGES   | Q | PADDING |         *
         * +---------+---+------/\/\-----+-------------+         *
         *********************************************************/
        int pages = 0;
        uint64_t p_len = PAGE_SIZE - (phdr[count].p_vaddr & page_mask);
        if (p_len > 0)
            pages++;
        uint64_t rem = phdr[count].p_memsz - p_len;
        pages += rem/PAGE_SIZE;
        if (rem % PAGE_SIZE)
            pages++;
        elf32_word_t len = phdr[count].p_filesz;
        segment_t *seg = segment_new();
        if (!seg) {
            printk("Failed allocating segment_t object\n");
            return -ENOMEM;
        }
        seg->segment_vaddr = phdr[count].p_vaddr;
        seg->segment_offset = phdr[count].p_offset;
        seg->size = len;
        seg->pages = pages;
        seg->flags = phdr[count].p_flags;
        seg_list_count++;
        page_count += pages;
        task_add_segment(task, seg);
    }
    void *image_base = NULL;
    if ((flags & ELF_PIE) == ELF_PIE) {
        image_base = (void*)vmem_alloc(vmem_pg_allocator, page_count, VM_BESTFIT);
        if (!image_base) {
            printk("Failed allocating %i pages from %s allocator\n", page_count, vmem_pg_allocator->name);
            return -ENOMEM;
	}
        printk("Allocated %i pages starting from %p\n", page_count, image_base);
    }
    //this binary is embedded into this program as a binary blob
    task_copy_pages(task, image_base, mem);
    task->entry_addr = (addr_t)image_base + hdr->e_entry;
    printk("Program entry at: %p\n", task->entry_addr);
    return 0;
}


struct elf_info elf_probe_bin (void *mem) {
    elf32_header_t *hdr32 = NULL;
    elf32_prog_header_t *phdr32 = NULL;
    elf64_header_t *hdr64 = NULL;
    elf64_prog_header_t *phdr64 = NULL;
    struct elf_info ei;
    if (!mem) {
        ei.type = UNKNOWN;
        goto out;
    }
    if (!is_elf_object(mem)) {
        printk("Not a valid ELF object!\n");
        ei.type = UNKNOWN;
        goto out;
    }
    int _class = get_elf_class(mem);
    if (_class == 1) {
        hdr64 = (void*)get_elf64_header(mem);
        phdr64 = (void*)get_elf64_prog_header(hdr64, mem);
        if (!phdr64) {
            printk("No ELF64 program header found!\n");
            ei.type =UNKNOWN;
            goto out;
        }
        else {
            ei.type = ELF64;
            ei.hdr = (void*)hdr64;
            ei.phdr = (void*)phdr64;
            goto out;
        } 
    }
    else if (_class == 0) {
        hdr32 = get_elf32_header(mem);
        phdr32 = get_elf32_prog_header(hdr32, mem);
        if (!phdr32) {
            printk("No ELF32 program header found!\n");
            ei.type =UNKNOWN;
            goto out;
        }
        else {
	    ei.type = ELF32;
	    ei.hdr = (void*)hdr32;
	    ei.phdr = (void*)phdr32;
            //elf32_iterate_phdr(hdr32, phdr32);
	    goto out;
        }
    }
    else {
        printk("Not a valid ELF object!\n");
        ei.type = UNKNOWN;
        goto out;
    }
    out:
        return ei;
}

