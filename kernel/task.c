#include <task.h>
#include <util.h>
#include <memory/vmem_sys.h>
#include <cpuid.h>
#include <memory/page.h>
#include <elf.h>

extern vmem_t *vmem_pg_allocator;

//TODO: Do we need a zone for each of these memory chunks. Because we 
//don't have many processes (just one user space process). Therefore 
//may be it is better to use the power of two allocator (kmalloc) to
//lower the overhead of zone allocator.

char* task_zone_name = "Task zone";
zone_t *task_z = NULL;

char* segment_zone_name = "Segment zone";
zone_t *segment_z = NULL;

#if defined(__i386)
uint64_t cs = USER_CS | 0x3;
uint64_t ds = USER_DS | 0x3;
#elif defined(__x86_64__)
uint64_t cs = REX_W_USER_CS | 0x3;
uint64_t ds = REX_W_USER_DS | 0x3;
#endif 

int startup_task_allocator(const void *module_data) {
    if (module_data != NULL) {
        printk("WARN: module_data is non NULL.");
    }
    task_z = create_zone(task_zone_name, sizeof(task_t), NULL, NULL, 0);
    if (!task_z) {
        printk("Failed allocting task zone!\n");
        return -ENOMEM;
    } 
    segment_z = create_zone(segment_zone_name, sizeof(segment_t), NULL, NULL, 0);
    if (!segment_z) {
        printk("Failed allocting segment zone!\n");
        return -ENOMEM;
    } 
    return 0;
}

task_t* task_new() {
    task_t *task_ptr =  zone_alloc(task_z, NULL, 0);
    if (!task_ptr)
        goto out;
    LIST_INIT(&(task_ptr->seg_list));
    task_ptr->nr_segments = 0;
    task_ptr->entry_addr = 0;
    task_ptr->stack_top = 0;
    task_ptr->stack_bot = 0;
    task_ptr->syscall_sysexit_stack = 0;
    task_ptr->syscall_sysexit_addr = 0;
    task_ptr->signal_sysexit_addr = 0;
    task_ptr->signal_sysexit_stack = 0;
    task_ptr->cr3 = 0;
    task_ptr->image_base_addr = 0;
    task_ptr->elf_base_addr = 0;
    task_ptr->pending_signal = 0;
    task_ptr->utmr_count = 0;
#ifdef LONGMODE
    init_task_timer_maps(&(task_ptr->utmrs), &(task_ptr->ktmrs));
#endif //LONGMODE

out:
    return task_ptr;
}

int task_load_image(task_t *task, void *bin, uint8_t flags) {
    struct elf_info ei = elf_probe_bin(bin);
    int ret = 0;
    task->elf_base_addr = task->image_base_addr + (PAGE_SIZE * STACK_SIZE);
    if (ei.type == ELF32) {
        int status = elf32_load(bin, (elf32_header_t*)ei.hdr, (elf32_prog_header_t*)ei.phdr, task, flags); 
        if (status) {
            printk("Failed loading image %p on task %p\n", bin, task);
            ret = -1;
            goto out;
        }
    }
    else {
	int status = elf64_load(bin, (elf64_header_t*)ei.hdr, (elf64_prog_header_t*)ei.phdr, task, flags); 
        if (status) {
            printk("Failed loading image %p on task %p\n", bin, task);
            ret = -1;
            goto out;
        }
    }
    /*if (flags & LOCATE_SYSEXIT_SYMS) {
        addr_t sym_addr = 0;
        if (!elf64_locate_sym((elf64_header_t*)ei.hdr, bin, "syscall_sysexit", &sym_addr)) {
            task->syscall_sysexit_stack = task->image_base_addr + (STACK_SIZE * PAGE_SIZE) - 64;
            task->syscall_sysexit_addr = (task->entry_addr & ~(PAGE_SIZE-1))+sym_addr;
            printk("Sysexit stack frame at: %p\n", task->syscall_sysexit_stack);
            printk("Syscall sysexit entry point at: %p\n", task->syscall_sysexit_addr);
        }
        if (!elf64_locate_sym((elf64_header_t*)ei.hdr, bin, "signal_sysexit", &sym_addr)) {
            task->signal_sysexit_stack = task->syscall_sysexit_stack - (SYSEXIT_STACK_SIZE + 64);
            task->signal_sysexit_addr = (task->entry_addr & ~(PAGE_SIZE-1))+sym_addr;
            printk("Signal sysexit entry point at: %p\n", task->signal_sysexit_addr);
        }
    }
    task->stack_top = task->signal_sysexit_stack - (SYSEXIT_STACK_SIZE + 64);
    task->stack_bot = task->image_base_addr;
    printk("Program stack frame at: %p\n", task->stack_top);
    printk("Program syscall stack frame at: %p\n", task->syscall_sysexit_stack);
    printk("Program signal stack frame at: %p\n", task->signal_sysexit_stack);*/
out:
    return ret;
}

void task_copy_pages(task_t *task, void* prog_base, void* bin_base) {
    segment_t *seg = NULL;
    LIST_FOREACH (seg, &(task->seg_list), seg_ent) {
        printk("ELF copy: 0x%x -> 0x%x\n", bin_base + seg->segment_offset, prog_base + seg->segment_vaddr);
        //Initialize memory to zero to prevent .bss from haveing garbage
        memset(prog_base + seg->segment_vaddr, 0, seg->pages * PAGE_SIZE);
        memcpy(prog_base + seg->segment_vaddr, bin_base + seg->segment_offset, 
                seg->size);
        //TODO: Set page read, write, exec bit when using virtual memory.
    }
}


void task_free(task_t *t) {
    extern zone_t *task_z;
    while (!LIST_EMPTY(&(t->seg_list))) {
        segment_t *s = LIST_FIRST(&(t->seg_list));
        LIST_REMOVE(&(t->seg_list), s, seg_ent);
        segment_free(s);
    }
    zone_free(task_z, (void*)t, 0);
}

//mapped into task_t and kernel page tables.
__section(".kernel_umem") void task_switch_and_exec(task_t *tsk, uint8_t flags) {
    if ((flags & EXEC_USER) == EXEC_USER) {
        #if defined(__i386__)
	__asm__ __volatile__ (
		"cli\n"
		"mov %0, %%ax\n"
		"mov %%ax, %%ds\n"
		"mov %%ax, %%es\n"
		"mov %%ax, %%fs\n"
		"mov %%ax, %%gs\n"
		"movl %5, %%esp\n"
		"pushl %0\n"
		"pushl %3\n"
		"pushf\n"
		"popl %%eax\n"
		"or $0x200, %%eax\n"
		"pushl %%eax\n"
		"pushl %1\n"
		"pushl %2\n"
		"movl %4, %%eax\n"
		"movl %%eax, %%cr3\n"
		"iret"
		:
		:"m"(ds), "m"(cs), "m"(tsk->entry_addr), "m"(tsk->stack_top), "m"(tsk->cr3),
		 "m"(tsk->syscall_sysexit_stack)
		:);
        #elif defined(__x86_64__)
	__asm__ __volatile__ (
		"cli\n"
		"mov %0, %%ax\n"
		"mov %%ax, %%ds\n"
		"mov %%ax, %%es\n"
		"mov %%ax, %%fs\n"
		"mov %%ax, %%gs\n"
		"movq %5, %%rsp\n"
		"pushq %0\n"
		"pushq %3\n"
		"pushfq\n"
		"popq %%rax\n"
		"orq $0x200, %%rax\n"
		"pushq %%rax\n"
		"pushq %1\n"
		"pushq %2\n"
		"movq %4, %%rax\n"
		"movq %%rax, %%cr3\n"
		"iretq"
		:
		:"m"(ds), "m"(cs), "m"(tsk->entry_addr), "m"(tsk->stack_top), "m"(tsk->cr3), 
		 "m"(tsk->syscall_sysexit_stack)
		:);
        #endif
    }
}

ADD_TASK_MODULE(task);
