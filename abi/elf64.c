#include <elf.h>
#include <printk.h>
#include <memory/vmem_sys.h>
#include <string.h>
extern vmem_t *vmem_pg_allocator;

void iterate_elf64_phdr(elf64_header_t *hdr, elf64_prog_header_t *phdr) {
    elf64_half_t count = 0;
    for (; count < hdr->e_phnum; count++) {
        printk("---------------------------\n");
        printk("Prog Header Type: 0x%x\n", phdr[count].p_type);
        printk("Prog Header Flags: 0x%x\n", phdr[count].p_flags);
        printk("Segment offset: 0x%x\n", phdr[count].p_offset);
        printk("Segment virt addr: 0x%x\n", phdr[count].p_vaddr);
        printk("Segment file size: 0x%x B\n", phdr[count].p_filesz);
        printk("Segment memory size: 0x%x B\n", phdr[count].p_memsz);
    } 
}

int elf64_locate_sym(elf64_header_t *hdr, void *mem, char* name, addr_t *addr) {
    addr_t ret = -EINVAL;
    if (!hdr || !name) {
        goto out;
    }
    elf64_section_header_t *shdr=get_elf64_section_header(hdr, mem); 
    elf64_half_t n_sections = hdr->e_shnum;
    if (!shdr || !n_sections) {
        goto out;
    }
    elf64_section_header_t* strtab_hdr1 = NULL;
    elf64_section_header_t* strtab_hdr2 = NULL;
    elf64_section_header_t* symtab_hdr = NULL;
    //find symbol table and string table
    for (elf64_half_t i=0; i<n_sections; i++) {
        if (is_elf64_symtab(shdr[i].sh_type, shdr[i].sh_flags)) {
            symtab_hdr = &shdr[i];
        }
        if (is_elf64_strtab(shdr[i].sh_type, shdr[i].sh_flags)) {
            if (!strtab_hdr1)
                strtab_hdr1 = &shdr[i];
            else
                strtab_hdr2 = &shdr[i];
        }
        if (strtab_hdr2 && symtab_hdr) {
            break;
        }
    }
    elf64_sym_t* symtab = (elf64_sym_t*)((addr_t)(mem + symtab_hdr->sh_offset));
    addr_t strtab[] = {(addr_t)(mem + strtab_hdr1->sh_offset), (addr_t)(mem + strtab_hdr2->sh_offset)};
    uint32_t nr_syms = symtab_hdr->sh_size/symtab_hdr->sh_entsize;
    for (int c=0; c<2; c++) {
        for (uint32_t i=0; i<nr_syms; i++) {
            if (symtab[i].st_name) {
                if (!strcmp(name, 
                    (char*)(strtab[c] + (addr_t)symtab[i].st_name))) {
                    ret = 0;
                    *addr = symtab[i].st_value;
                    break;
                }
            }
        }
    }
out:
    return ret;
}

int elf64_load(void *mem, elf64_header_t *hdr, elf64_prog_header_t *phdr, 
                  task_t *task, uint8_t flags) {
    elf64_half_t count = 0;
    int page_count = 0;
    int seg_list_count = 0;
    uint64_t page_mask = PAGE_SIZE - 1;
    //printk("ELF64_load phnum : %i page sz : %l memsize : %l\n", hdr->e_phnum, PAGE_SIZE, phdr[0].p_memsz);
    if (!task) {
        printk("Not a valid task!");
        return -EINVAL;
    } 
    for (; count < hdr->e_phnum; count++) {
        if (! (phdr[count].p_type == PT_LOAD ||
            phdr[count].p_type == PT_DYNAMIC)) {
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
        elf64_word_t len = phdr[count].p_filesz;
        segment_t *seg = segment_new();
        if (!seg) {
            printk("Failed allocating segment_t object\n");
            return -ENOMEM;
        }
        seg->segment_vaddr = phdr[count].p_vaddr;
        seg->segment_offset = phdr[count].p_offset;
        seg->align = phdr[count].p_align;
        seg->size = len;
        seg->pages = pages;
        seg->flags = phdr[count].p_flags;
        seg_list_count++;
        page_count += pages;
        task_add_segment(task, seg);
    }
    void *image_base = NULL;
    if ((flags & ELF_PIE) == ELF_PIE) {
        image_base = (void*)task->elf_base_addr;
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


