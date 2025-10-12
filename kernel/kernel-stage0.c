#include <early_vga_2.h> 
#include <boot/boot.h>
#include <util.h>
#include <printk.h>
#include <types.h>
#include <malloc.h>
#include <mem.h>
#include <zone.h>
#include <module.h>
#include <early_uart.h>
#include <task.h>
#include <interrupts.h>
#include <descr_tbls.h>
#include <utils/gzip.h>
#include <i8259.h>
#include <elf.h>

#define KMEM_SIZE KB*KB*10   //10M

//Get multiboot info
multiboot_info_t* mbinf = NULL; 
multiboot_header_t *mhdr = NULL;

task_t* task_load_stage1_kernel();
task_t* task_load_app_core_boot();
void kernel_init(int serdev_id);
extern void switch_long(addr_t t);
void decompress_stage1_kernel();

void kernel_main() {
    mhdr = get_multiboot_header();  
    mbinf = get_multiboot_info();   
    extern  uint64_t kstart;    //This is the starting address
    extern  uint64_t kend;      //This is the ending address

    int_disable();
    kernel_init(0); 
    printk("[MobyDick Stage-0 Loading...] \n\n");
    printk("Multiboot Info Found At:        0x%x\n", mbinf);
    printk("Kernel Starting with Args:      %s\n", (char*)mbinf->cmdline);
    printk("Detected Lower Mem:             %u KB\n", mbinf->mem_lower);
    printk("Detected Higher Mem:            %u KB\n", mbinf->mem_upper);

    uint64_t kernel_size_bytes = (uint64_t)(&kend - &kstart);
    printk("Kernel loaded at:               0x%x\n", &kstart);
    printk("Kernel end at:                  0x%x\n", &kend);
    printk("Kernel size at Stage-0:         %l bytes\n", kernel_size_bytes);
    printk("\n");

    //--0x1--
    init_gdt32();
    init_idt32();

    startup_module_init();
    task_load_app_core_boot();
    decompress_stage1_kernel();
    task_t* t = task_load_stage1_kernel();
    if (t)
        switch_long(t->entry_addr);
    else
        printk("Failed allocating a task for long mode kernel\n");
}

void kernel_init(int serdev_id) {
    //Setup console, initialize serial device
    early_uart_init();
    console_init2(serdev_id);   
}


void decompress_stage1_kernel() {
    extern addr_t _binary_mobydick_stage1_elf_gz_start;
    extern addr_t _binary_mobydick_stage1_elf_gz_end;
    extern addr_t mem_hole;
    size_t size_ptr = &_binary_mobydick_stage1_elf_gz_end - &_binary_mobydick_stage1_elf_gz_start;
    printk("Uncompressing stage1 kernel...\n");
    gzip_mem_inflate((void*)&_binary_mobydick_stage1_elf_gz_start, size_ptr, (char*)&mem_hole); 
    printk("Done uncompressing stage1 kernel.\n");
}

task_t* task_load_stage1_kernel() {
    extern addr_t mem_hole;
    task_t *task = task_new();
    if (!task) {
        printk("Invalid task!! Failed launching stage-1 kernel!\n");
        goto out;
    }
    task->image_base_addr = 0x800000;
    int status = task_load_image(task, (void*)&mem_hole, ELF_PIE);
    if (status) {
        printk("Failed launching stage-1 kernel!\n");
        goto out;
    }
out: 
   return task;
}

task_t* task_load_app_core_boot() {
    task_t *task = task_new();
    extern addr_t _binary_boot_16_start; 
    if (!task) {
        printk("Invalid task!! Failed loading app core boot code!\n");
        goto out;
    }
    printk("Loading 16bit real more app core bootstrap code from %p\n", &_binary_boot_16_start);
    int status = task_load_image(task, &_binary_boot_16_start, 0);
    if (status) {
        printk("Failed loading app core boot code!\n");
        goto out;
    }
out: 
   return task;
}
