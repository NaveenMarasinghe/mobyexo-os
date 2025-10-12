#include <printk.h>
#include <util.h>
#include <zone.h>
#include <vmem_sys.h>
#include <malloc.h>

extern  uint64_t kstart;	//This is the starting address of kernel
extern  uint64_t kdma_end;	//This is where DMA memory ends
extern  uint64_t kend;		//This is the ending address of .text + .data + .rodata + .bss

zone_t *vmem_z;			//Vmem zone
char *vmem_zone_name = "Vmem zone";

addr_t wired_head;
addr_t wired_top;
addr_t unmapped_head;
/*
 * boot_flag: Is 1 if we are still running without vmem page allocator.
 *       0 otherwise.
 */
uint8_t boot_flag;

/*
 * free_bp_map: Bitmap of free bootstrap pages
 */
uint8_t free_bp_map[NR_BOOTSTRAP_PAGES];

/*
 * bps: Bootstrap pages
 */
void *bps;
void *bps_end;
/*
 * nr_bp_pages: Number of bootstrap pages
 */
uint32_t nr_bp_pages;

/*
 * vmem page llocator
 */
char *vmem_pgalloc_name = "vmem page allocator";
vmem_t *vmem_pg_allocator = NULL;

uint8_t boot_pages[PAGE_SIZE * NR_BOOTSTRAP_PAGES] __attribute__ ((aligned(PAGE_SIZE)));

/*
 * Three bootstrap zones...
 */
extern zone_t zones_z;
extern zone_t kegs_z;
extern zone_t buckets_z;
extern addr_t alloc_ext(void *vmem, uint32_t flags);

int mem_startup(const void *arg) {
	mem_startup_module_data_t *msd = (mem_startup_module_data_t*)arg;
	if (!msd) {
	    printk("mem_startup: Bad mem startup data!");
	    hcf();
	}
#ifdef STAGE_0
	multiboot_info_t *mbinfo = *msd->boot_info;
        if (!mbinfo) {
	    printk("mem_startup: Unable to locate multiboot info!");
	    hcf();
	}
#endif //STAGE_0
	printk("Starting up Memory allocators\n");
	boot_flag = 1;
	/*if ((mbinfo->mem_upper * KB) < MIN_PMEM) {
		printk("Insufficient Memory [ < %u GB]\n", MIN_PMEM/(1024*1024*1024));
		hcf();
	}*/	
	wired_head = (addr_t)&kend;
	MEM_ALIGN(wired_head, PAGE_SIZE);
	wired_top = KMEM_WIRED_END;
	MEM_ALIGN(unmapped_head, PAGE_SIZE);

	//Initialize boot page allocator
	nr_bp_pages = NR_BOOTSTRAP_PAGES;
	bps 	    = boot_pages;
	bps_end     = &boot_pages[PAGE_SIZE * nr_bp_pages];
	
	printk("Initializing Bootstrap Pages [%p]\n", bps);
	INIT_FREE_BP_MAP(free_bp_map, nr_bp_pages);
	
        //printk("WIRED TOP >>>> %p\n", wired_top);
        //printk("WIRED HEAD >>>> %p\n", wired_head);
        //printk("BPS START >>>> %p\n", bps);
        //printk("BPS   END >>>> %p\n", bps_end);
	//Boostratp zones zone
	if (bootstrap_zones(3 * MIN_PAGES_FOR_BOOTSTRAP_ZONE) < 0) {
		printk("Failed bootstrapping zones zone!\n");
		hcf();
	}
	
	
	//Create Vmem zone
	printk("Creating vmem zone\n");
	vmem_z = create_zone(vmem_zone_name, sizeof(vmem_t), NULL, NULL, 0);
	if (!vmem_z) {
		printk("Failed creating vmem zone!\n");
		hcf();
	}

	//Create Vmem page allocator
	size_t arena_size = (wired_top - wired_head)/PAGE_SIZE;
	uint16_t err;
	printk("Setting up vmem page allocator\n");
	if (!(vmem_pg_allocator = start_vmem_sys(vmem_pgalloc_name, arena_size*PAGE_SIZE, PAGE_SIZE, &err, wired_arena_alloc, 0))) {
	    printk("Vmem page allocator startup failed! %u page size : %l  arena size : %l \n", err, PAGE_SIZE, arena_size);
            hcf();
	}

	printk("Change from bootstrap page allocator to vmem page allocator.\n");
	//Set page allocator pointers in 3 bootstrap zones and vmem zone immediately.
	zone_set_allocator_ext(&zones_z, alloc_ext, vmem_pg_allocator, VM_BESTFIT);
	zone_set_allocator_ext(&kegs_z, alloc_ext, vmem_pg_allocator, VM_BESTFIT);
	zone_set_allocator_ext(&buckets_z, alloc_ext, vmem_pg_allocator, VM_BESTFIT);
	zone_set_allocator_ext(vmem_z, alloc_ext, vmem_pg_allocator, VM_BESTFIT);
	//Initialize kernel heap allocator. For allocations less than a page this will act as a
	//power of two allocator. For larger allocators this will allocate pages from page allocator.
	init_kmalloc(alloc_ext, vmem_pg_allocator, VM_BESTFIT);
	//Done bootstrapping...
	boot_flag = 0;
  
	printk("Vmem page allocator started: 0x%x\n", vmem_pg_allocator);
	/*vmem_addr_t pg_addr = vmem_alloc(vmem_pg_allocator, 1, VM_BESTFIT);
	printk("Page alloced : 0x%x\n", pg_addr);
	vmem_addr_t pg_addr2 = vmem_alloc(vmem_pg_allocator, 1, VM_BESTFIT);
	printk("Page alloced : 0x%x\n", pg_addr2);*/
	return 0;
}

ADD_MEM_MODULE(vmem);
