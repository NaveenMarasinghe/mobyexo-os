#include <malloc.h>
#include <vmem_sys.h>
#include <mem.h>
#include <printk.h>

extern addr_t wired_head;
extern addr_t wired_top;

//We need zones for 16, 32, 64, 128, 256, 512, 1024, 2048, 4096
#if defined(__i386)
zone_t *kmalloc_pow2_zones[8];
char *kmalloc_pow2_zone_names[] = {"16b", "32b", "64b", "128b", "256b", "512b", "1024b", "2048b"};
uint16_t kmalloc_pow2_zone_sizes[] = {16, 32, 64, 128, 256, 512, 1024, 2048};
#else //__x86_64__
zone_t *kmalloc_pow2_zones[9];
char *kmalloc_pow2_zone_names[] = {"16b", "32b", "64b", "128b", "256b", "512b", "1024b", "2048b", "4096b"};
uint16_t kmalloc_pow2_zone_sizes[] = {16, 32, 64, 128, 256, 512, 1024, 2048, 4096};
#endif //__i386

uint8_t kmalloc_flag = 0;
extern vmem_t *vmem_pg_allocator;

addr_t wired_arena_alloc(size_t size, uint16_t flags, uint16_t *err) {
    flags = flags; //TODO: Remove after flags is used
    if (size + wired_head > wired_top) {
        *err = ENOMEM;
        return NULL;
    }
    MEM_ALIGN(wired_head, PAGE_SIZE);
    addr_t addr = wired_head;
    wired_head += size;
    *err = 0;
        //printk("WIRED HEAD >>>> %p\n", wired_head);
    return addr;
}

int init_kmalloc(zone_alloc_ext zae, void* vmem, uint32_t flags) {
    if (kmalloc_flag)
        return 0;
    int i=0;
#if defined (__i386)
#define POW2_LIMIT 8
#else
#define POW2_LIMIT 9
#endif //__i386
    for(; i<POW2_LIMIT; i++) {
        kmalloc_pow2_zones[i] = create_zone(kmalloc_pow2_zone_names[i], kmalloc_pow2_zone_sizes[i], 
                        NULL, NULL, 0);
        zone_set_allocator_ext(kmalloc_pow2_zones[i], zae, vmem, flags);
    }
    kmalloc_flag = 1;
    return 0;
}

void* kmalloc(size_t size) {
    if (!kmalloc_flag) {
        return NULL;
    }
    if (size < 16)
        size = 16;
#if defined(__i386)
    if (size <= kmalloc_pow2_zone_sizes[7]) {
#else  //x86_64
    if (size <= kmalloc_pow2_zone_sizes[8]) {
#endif //__i386
        int idx = ((size == (1ULL << MSB64(size)))?MSB64(size):(MSB64(size) + 1)) - MSB64(kmalloc_pow2_zone_sizes[0]);
        zone_t *z = kmalloc_pow2_zones[idx];
        if (!z) {
            return NULL;
        }
        return zone_alloc(z, NULL, 0);
    }
    else if (vmem_pg_allocator){
        uint16_t nr_pages = ((size/PAGE_SIZE)==0)?1:((size%PAGE_SIZE)?(size/PAGE_SIZE)+1:size/PAGE_SIZE);
        return (void*)vmem_alloc(vmem_pg_allocator, nr_pages, VM_BESTFIT);
    }
    else {
        return NULL;
    }
}

void kfree(void *ptr) {
    return;
}

