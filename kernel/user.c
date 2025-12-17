#include <user.h>
#include <syscall.h>
#include <elf.h>
#include <cpuid.h>
#include <memory/vmem_sys.h>
#include <msr.h>
#include <apic.h>

extern vmem_t *vmem_pg_allocator;
task_t *user_task = NULL;

#if defined (NO_STAGE) || defined (STAGE_1)
task_t* exec_user(void *img_addr) {
    task_t *task = task_new();
    if (!task) {
        printk("Failed executing foo test!\n");
        goto out;
    }
    pml4_table_t *pml4 = (pml4_table_t*)read_cr3();
    if (!pml4) {
        task_free(task);
        task = NULL;
        goto out;
    }
    //Idenityt map 1GiB up for the user space task
    id_map_range(pml4, USER_VM_START_ADDR, 100, ENTRY_RW | ENTRY_USER);
    task->image_base_addr = USER_VM_START_ADDR;
    task->cr3 = get_cr3(pml4, 0, 0);
    
    int status = task_load_image(task, img_addr, ELF_PIE);
    if (status) {
        printk("Failed loading ELF image from %p!\n", img_addr);
        task_free(task);
        task=NULL;
        goto out;
    }
    switch_to_user(task);
out: 
   //TODO: release task
   return task;
}


void reload_user(task_t *task) {
   //extern addr_t _binary_init_start;
   //task_copy_pages(task, (void*)task->elf_base_addr, &_binary_init_start); 
   task_copy_pages(task, (void*)task->elf_base_addr, (void*)task->image_base_addr); 
   switch_to_user(task);
}


task_t* exec_user2(void *img_addr) {
    task_t *task = task_new();
    if (!task) {
        printk("Failed executing foo test!\n");
        goto out;
    }
    pml4_table_t *pml4 = create_page_table(ENTRY_RW);
    if (!pml4) {
        task_free(task);
        task = NULL;
        goto out;
    }
    //Map page to 0x0 and set it READ ONLY for USER
    addr_t null_page = (addr_t)vmem_alloc(vmem_pg_allocator, 1, VM_BESTFIT);
    int map_ret = 0;
    map_ret = map_page(pml4, ENTRY_USER, 0x0, null_page); 
    if (map_ret) {
        task_free(task);
        task = NULL;
        goto out; 
    }
    //Idenityt map 1GiB and up for the user space task
    map_ret = id_map_range(pml4, USER_VM_START_ADDR, 512, ENTRY_RW | ENTRY_USER);
    if (map_ret) {
        task_free(task);
        task = NULL;
        goto out; 
    }
    //Identity map 2MiB (kernel page) in to user space. This region contains 
    //the section .kernel_umem (code that needs to be shared between user and kernel space
    //for syscalls, signals etc. to work)
    map_ret = id_map_range(pml4, 0x800000, 1,  ENTRY_USER);
    if (map_ret) {
        task_free(task);
        task = NULL;
        goto out; 
    }
    //Set pg_flags of the task to PG_ID_MAPPED and PG_USER for page_fault_handler's use
    task->pg_flags = (PG_ID_MAPPED | PG_USER);
    task->image_base_addr = USER_VM_START_ADDR;
    task->cr3 = get_cr3(pml4, 0, 0);
    int status = task_load_image(task, img_addr, ELF_PIE | LOCATE_SYSEXIT_SYMS);
    if (status) {
        printk("Failed loading ELF image from %p!\n", img_addr);
        goto out;
    }
   
    user_task = task;
    printk("About to switch to user mode:\n");
    printk("  entry_addr: %p\n", task->entry_addr);
    printk("  stack_top: %p\n", task->stack_top);
    printk("  cr3: %p\n", task->cr3);
    switch_to_user(task);
out: 
    return task;
}

void switch_to_user(task_t *tsk) {
    printk("Calling task_switch_and_exec...\n");
    task_switch_and_exec(tsk, EXEC_USER);
    printk("ERROR: Returned from task_switch_and_exec!\n");
}
#endif //STAGE_1

