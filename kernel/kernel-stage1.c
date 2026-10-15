#include <early_vga_2.h> 
#include <boot/boot.h>
#include <util.h>
#include <printk.h>
#include <i8259.h>
#include <i8253.h>
#include <interrupts.h>
#include <types.h>
#include <malloc.h>
#include <mem.h>
#include <zone.h>
#include <module.h>
#include <bus.h>
#include <early_uart.h>
#include <user.h>
#include <descr_tbls.h>
#include <memory/page.h>
#include <apic.h>
#include <ioapic.h>
#include <clocks.h>
#include <apic_timer.h>
#include <acpi.h>
#include <ktests.h>
#include <x86_faults.h>

#define KMEM_SIZE KB*KB*10   //10M

__section(".kernel_umem") uint64_t kernel_cr3=0 ;

void do_kernel_init(int serdev_id);
void kernel_init_done();
int remap_memory();
void load_banner();
void launch_user();
void print_date();

extern cpuid_t cpuid_obj;

void kernel_main() {
    extern  uint64_t kstart;    //This is the starting address
    extern  uint64_t kend;      //This is the ending address
    extern syshz_t syshz;

    uint64_t kernel_size_bytes = ((uint64_t)&kend - (uint64_t)&kstart);

    int_disable();
    do_kernel_init(0);

    printk("[MobyDick Stage-1 Loading...] \n\n");
    printk("Kernel loaded at:               0x%x\n", &kstart);
    printk("Kernel end at:                  0x%x\n", &kend);
    printk("Kernel size at Stage-1:         %l bytes\n", kernel_size_bytes);
    printk("\n");
    printk("Initializing 8259A PIC...\n");
    init_8259A(0x20, 0x28);
    printk("8259A PIC initialized.\n");

    printk("Initializing startup modules...\n");
    startup_module_init();
    printk("Startup modules initialized.\n");
    printk("Initializing startup devices...\n");
    if (startup_device_init() < 0) {
        printk("Failed to startup device initialization\n");
        hcf();
    }
    printk("Startup devices initialized.\n");

    //remap memory
    printk("Remapping memory...\n");
    if (remap_memory()) {
        printk("Failed to remap memory\n");
        hcf();
    }
    printk("Memory remapped successfully.\n");

    //setup following interrupt handlers...
    unregister_interrupt_handler(0xe);
    register_interrupt_handler(0xe, page_fault_handler, -1, NULL);

    //Initialize ACPI
    init_acpi();

    //Finish kernel initialization
    kernel_init_done();

    //Initialize APIC. Memory is mapped correctly at this point.
    init_apic();
    init_ioapic();

    //setup PIT clock
    //calculate cpu and QPI/FSB clock rates
    if (update_clock_hz(PIT_CLK_SRC)) {
        printk("Couldn't caliberate clocks, giving up!!!...\n");
        hcf();
    }
    printk("CPU  Freq        (MHz): %i\n", syshz.cpu_hz/(1000000));
    printk("BCLK Freq        (MHz): %i\n", syshz.base_clock_hz/(1000000));
    printk("TSC  Freq        (MHz): %i\n", syshz.tsc_hz/(1000000));
    printk("APIC TIMER  Freq (MHz): %i\n", syshz.apic_timer_hz/(1000000));

    //caliberate clocks
    set_clocks();

    apic_timer_init();
    
    // Initialize PS/2 controller
    extern int i8042_init(void);
    printk("Initializing PS/2 controller...\n");
    if (i8042_init() == 0) {
        printk("PS/2 controller initialized successfully.\n");
        
        // Read back configuration to verify interrupts are enabled
        outb(0x20, 0x64);  // Read command byte
        delay(10);
        if (inb(0x64) & 0x1) {  // Check if output buffer is full
            uint8_t config = inb(0x60);
            printk("i8042 config byte: 0x%x (Port1 IRQ %s)\n", 
                   config, (config & 0x1) ? "ENABLED" : "DISABLED");
        }
    } else {
        printk("Warning: PS/2 controller initialization failed.\n");
    }
    
    // Initialize keyboard system
    extern void keyboard_init(void);
    extern void keyboard_interrupt_init(void);
    keyboard_init();
    keyboard_interrupt_init();
    printk("Keyboard initialized (polling mode - QEMU workaround).\n");
    
    int_enable();
#ifdef __KTEST_APIC_TIMER__
    test_apic_timer();
#endif //__KTEST_APIC_TIMER__
#ifdef __KTEST_CLK__
    test_clocks();
#endif //__KTEST_CLK__
#ifdef __KTEST_KTIMER__
    test_ktimer();
#endif //__KTEST_KTIMER__
    print_date();
    printk("Kernel stage-1 started...\n");
    load_banner();
    //init_smp();
    launch_user();
}

void do_kernel_init(int serdev_id) {
    //Setup console, initialize serial device
    kernel_cr3 = read_cr3();
    init_idt64();
    init_interrupt_vector();
    setup_fault_handlers();
    early_uart_init();
    console_init2(serdev_id);   
    ktimer_wheel_init();
}

int remap_memory() {
    /*
     * NOTE: 64bit SWITCH CODE ONLY IDENTITY MAPS FIRST 1GiB REGION
     * OF MEMORY. REMAP UPTO 4GiB OR APIC WONT WORK AS APIC BASE
     * ADDR IS AT 0xFEE00000.
     */
    int ret = 0;
    pml4_table_t *pml4 = (pml4_table_t*)read_cr3();
    ret = id_map_range(pml4, 0x0, 2048, ENTRY_RW);
    /*map virtual USER_COPY_PAGE_ADDR to PURGATORY_PAGE_ADDR*/
    map_page(pml4, ENTRY_RW, USER_COPY_PAGE_ADDR, PURGATORY_PAGE_ADDR);
    return ret;
}

void kernel_init_done() {
    kernel_cr3 = read_cr3(); 
    /* 
     * NOTE: WE ALREADY HAVE A 64bit GDT AT THIS POINT, BUT MEMORY
     * FOR IT COMES FROM BELOW 2MiB MARK (FROM STAGE0 KERNEL 
     * PAGE ALLOCATOR). WE SHALL NOT USE THAT AS WE WILL 
     * MAP EVERY THING BELOW 2MiB TO NULL PAGE PAGE IN THE USER SPACE.
     * THEREFORE ANY SEGMENT LOAD FROM USER SPACE WILL RESULT IN A GP 
     * FAULT. THEREFORE WE RECREATE 64bit GDT ABOVE 2MiB MARK.
     */
    init_gdt64();
}

void print_date() {
    rtc_datetime_t rtc;
    if (!get_rtc_datetime(&rtc)) {
        printk("%i-%i-%i|%i:%i:%iUTC: ", rtc.year, rtc.month, rtc.day, rtc.hour, rtc.minute, rtc.second);
    }
}

void load_banner() {
    extern int _binary_mobydick_banner_start;
    extern int _binary_mobydick_banner_size;
    size_t s =  (size_t)&_binary_mobydick_banner_size;
    char *banner = (char*)&_binary_mobydick_banner_start;
    for (size_t i=0; i<s; i++) {
        printk("%c", banner[i]);
    }
    printk("\n");
}

void launch_user() {
    //extern addr_t _binary_init_start;
    //task_t *tsk = exec_user2((void*)&_binary_init_start);
    //extern addr_t _binary_testio_start;
    //task_t *tsk = exec_user2((void*)&_binary_testio_start);
    extern addr_t _binary_shell_start;
    task_t *tsk = exec_user2((void*)&_binary_shell_start);
    tsk = tsk;
}

void init_smp() {
    extern acpi_t acpi_obj;
    extern apic_t apic_obj;
    extern int _binary_boot_16_o_start;
    struct __madt_rec__ *rec_list_item = NULL;
    int ret = 0;
    apic_t *apic = &apic_obj;

    apic_reg_t reg;
    //TODO: Handle this for cases where there are more than 1
    //IOAPIC. Implementation below assumes ther will always be
    //just one IOAPIC.
    LIST_FOREACH(rec_list_item, &(MADT_LAPIC_LIST(acpi_obj)), entry) {
        madt_lapic_t *lapic_madt = MADT_LAPIC(rec_list_item->header);
        if (lapic_madt->apic_cpu_id == 0)
            continue;
        printk(">>>>> %i : %i : %i\n", lapic_madt->apic_cpu_id, lapic_madt->apic_id, lapic_madt->flags);
        //apic_reg_t *reg_ptr = NULL;
        //reg_ptr = APIC_READ_REG(apic, APIC_ICR_REGS);
        //Do init IPI
        reg.data[0] = (lapic_madt->apic_cpu_id << 24); 
        APIC_WRITE_REG(apic, (APIC_ICR_REGS_HI), reg);
        reg.data[0] = 0x00004500;
        APIC_WRITE_REG(apic, APIC_ICR_REGS_LO, reg);

        //Do SIPI
        if (lapic_madt->apic_cpu_id < 2) {
        reg.data[0] = (lapic_madt->apic_cpu_id << 24); 
        APIC_WRITE_REG(apic, (APIC_ICR_REGS_HI), reg);
        reg.data[0] = 0x00004600 | 9; //(((uint64_t)(&_binary_boot_16_o_start))/4096);
        APIC_WRITE_REG(apic, APIC_ICR_REGS_LO, reg);
        }
    }
    while(1);
}

