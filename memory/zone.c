#include <zone.h>

#include <types.h>
#include <printk.h>
#include <util.h>
#include <vmem_sys.h>
#include <malloc.h>
#include <string.h>
#include <bitset.h>

extern vmem_t *vmem_pg_allocator; 
extern addr_t alloc_ext(void*, uint32_t);

struct __keg_args__;
typedef struct __keg_args__ keg_args;

struct __bucket_args__;
typedef struct __bucket_args__ bucket_args;


struct __zone_bootstrap_conf__;
typedef struct __zone_bootstrap_conf__ zone_bootstrap_conf_t;

int __bootstrap_zone__(zone_bootstrap_conf_t *zone_conf, uint32_t nr_pages);

struct __zone_bootstrap_conf__ {
    zone_t *zone;
    char *zone_name;
    keg_t *keg; 
    bucket_t *buckets;
    size_t nr_bucket_items;
    addr_t bucket_items;
    obj_construct ocon;
    obj_destruct odes;
};


/* 
 * Use these to bootstrap initial zones for zone and kegs
 */

#define ZONE_BKT_ITEMS 64
zone_t zones_z;
char * zones_name = "Zones Zone";
bucket_t zones_boot_buckets[MAX_BUCKETS];
keg_t zones_boot_keg;
addr_t zone_ptrs[MAX_BUCKETS][ZONE_BKT_ITEMS];

#define KEG_BKT_ITEMS 64
zone_t kegs_z;
char * kegs_name = "Kegs Zone";
bucket_t kegs_boot_buckets[MAX_BUCKETS];
keg_t kegs_boot_keg;
addr_t keg_ptrs[MAX_BUCKETS][KEG_BKT_ITEMS];

#define BUCKET_BKT_ITEMS 64
zone_t buckets_z;
char * buckets_name = "Buckets Zone";
bucket_t buckets_boot_buckets[MAX_BUCKETS];
keg_t buckets_boot_keg;
addr_t bucket_ptrs[MAX_BUCKETS][BUCKET_BKT_ITEMS];

#define SLAB_BITMASK_SIZE PAGE_SIZE/SLAB_SMALLEST_UNIT

struct __keg_args__ {
    zone_t *zone;
};

/*
 * Initialize the zone where all the zones come from.
 * Name of this zone is zone_z and it's in BSS.
 */
int bootstrap_zones(uint32_t nr_pages) {
    if (nr_pages < 3 * MIN_PAGES_FOR_BOOTSTRAP_ZONE)
        return ENOMEM;
    int ret = 0;
    zone_bootstrap_conf_t zones_conf;
    zones_conf.zone = &zones_z;
    zones_conf.zone_name =  zones_name;
    zones_conf.keg = &zones_boot_keg;
    zones_conf.buckets =  (bucket_t*)zones_boot_buckets;
    zones_conf.nr_bucket_items = ZONE_BKT_ITEMS;
    zones_conf.bucket_items = (addr_t)zone_ptrs;
    zones_conf.ocon = NULL; 
    zones_conf.odes = NULL; 
    if ((ret = __bootstrap_zone__(&zones_conf, MIN_PAGES_FOR_BOOTSTRAP_ZONE)))
        return ret;

    zone_bootstrap_conf_t kegs_conf;
    kegs_conf.zone = &kegs_z;
    kegs_conf.zone_name =  kegs_name;
    kegs_conf.keg = &kegs_boot_keg;
    kegs_conf.buckets =  (bucket_t*)kegs_boot_buckets;
    kegs_conf.nr_bucket_items = KEG_BKT_ITEMS;
    kegs_conf.bucket_items = (addr_t)keg_ptrs;
    kegs_conf.ocon = NULL; 
    kegs_conf.odes = NULL; 
    if ((ret = __bootstrap_zone__(&kegs_conf, MIN_PAGES_FOR_BOOTSTRAP_ZONE)))
        return ret;
    
    zone_bootstrap_conf_t buckets_conf;
    buckets_conf.zone = &buckets_z;
    buckets_conf.zone_name =  buckets_name;
    buckets_conf.keg = &buckets_boot_keg;
    buckets_conf.buckets =  (bucket_t*)buckets_boot_buckets;
    buckets_conf.nr_bucket_items = BUCKET_BKT_ITEMS;
    buckets_conf.bucket_items = (addr_t)bucket_ptrs;
    buckets_conf.ocon = NULL; 
    buckets_conf.odes = NULL; 
    if ((ret = __bootstrap_zone__(&buckets_conf, MIN_PAGES_FOR_BOOTSTRAP_ZONE)))
        return ret;

    return ret;
}

int __bootstrap_zone__(zone_bootstrap_conf_t *zone_conf, uint32_t nr_pages) {
    /*
     * Don't call zone_setup(). 
     * We are still booting, it's not initialized until we return.
     */
    if (nr_pages < MIN_PAGES_FOR_BOOTSTRAP_ZONE)
        return ENOMEM;
    if (!MEM_BOOTSTRAP())
        return -1;
    slab_t *slb = NULL;
    int ret = 0;
    zone_conf->zone->name = zone_conf->zone_name;
    zone_conf->zone->size = sizeof(zone_t);
    zone_conf->zone->ocon = zone_conf->ocon;
    zone_conf->zone->odes = zone_conf->odes;
    LIST_INIT(&(zone_conf->zone->bh));
    /*
     * Create buckets manually.
     * Don't call bucket_constructor().
     * We have pre created MAX_BUCKETS number of buckets in BSS,
     * to complete the boot process.
     */
    for (int i=0; i<MAX_BUCKETS; i++) {
        zone_conf->buckets[i].bitmap = 0;
        zone_conf->buckets[i].nr_free = 0;
        zone_conf->buckets[i].nr_items = zone_conf->nr_bucket_items;
        zone_conf->buckets[i].obj = (addr_t*)(zone_conf->bucket_items + 
                        (addr_t)(i * zone_conf->nr_bucket_items * sizeof(addr_t)));
        for (size_t j=0; j<zone_conf->nr_bucket_items; j++) {
            zone_conf->buckets[i].obj[j] = 0;
        }
        LIST_INSERT_HEAD(&(zone_conf->zone->bh), &(zone_conf->buckets[i]), bktent);
    }
    zone_conf->zone->bucket_size = BUCKET_CAPACITY;

    bucket_t *lbkt = LIST_FIRST(&(zone_conf->zone->bh));
    LIST_REMOVE(&(zone_conf->zone->bh), lbkt, bktent);
    zone_conf->zone->new_bucket = lbkt;
    lbkt = LIST_FIRST(&(zone_conf->zone->bh));
    LIST_REMOVE(&(zone_conf->zone->bh), lbkt, bktent);
    zone_conf->zone->old_bucket = lbkt;
    
    /*
     * Similar to above create a keg manually.
     * Don't call constructors.
     */
    zone_conf->keg->zone = zone_conf->zone;
    LIST_INIT(&(zone_conf->keg->full));
    LIST_INIT(&(zone_conf->keg->partial));
    LIST_INIT(&(zone_conf->keg->empty));
    zone_conf->zone->keg = zone_conf->keg;

    /*
     * With bootstrap pages create slabs for zone objects.
     * We will use 2 pages for zone_t slabs.
     */
    zone_args za;
    za.size = sizeof(zone_t);
    za.name = NULL;
    za.args = NULL;
    za.flags = 0;
    za.ocon = zone_conf->zone->ocon;
    za.odes = zone_conf->zone->odes;
    za.target_pgsz = PAGE_SIZE;
    for (uint32_t i=0; i<nr_pages; i++) {
        addr_t page_addr = 0;
        GET_FREE_BP(page_addr)
        if (init_slab(zone_conf->keg, &slb, (void*)page_addr,&za)) {
            printk("INIT SLAB FAILED\n");
            hcf();
        }
        LIST_INSERT_HEAD(&(zone_conf->keg->full), slb, slbent);
    
    }
    if (keg_fill_bucket(zone_conf->keg, zone_conf->zone->old_bucket, 0) == BUCKET_FILL_FAILED) {
        printk("Not Enough Bootstrap Pages to Continue\n");
        hcf();
    }
    if (keg_fill_bucket(zone_conf->zone->keg, zone_conf->zone->new_bucket, 0) == BUCKET_FILL_FAILED) {
        printk("Not Enough Bootstrap Pages to Continue\n");
        hcf();
    }
    return ret;
}


zone_t* create_zone(char *name, size_t size, obj_construct ocon, obj_destruct odes, 
        uint32_t flags) {
    zone_args za;
    za.name = name;
    za.args = NULL;
    za.size = size;
    za.ocon = ocon;
    za.odes = odes;
    za.flags = flags;
    za.target_pgsz = PAGE_SIZE;
    //Get a zone from the zones zone. (For the time being set args to NULL)
    zone_t *z = zone_alloc(&zones_z, NULL, 0);  
    //Construct the zone.
    zone_setup(z, &za);
    return z;
}

/*
int destroy_zone(zone_t *zone) {
    return 0;
}
*/

int zone_setup(void *mem, void *args) {
    if (!mem) {
        return -1;
    }
    zone_t *z = mem;
    zone_args *za = args;
    z->name = za->name;
    z->size = za->size;
    z->ocon = za->ocon;
    z->odes = za->odes;
    z->flags = za->flags;
    slab_t *slb = NULL;
    LIST_INIT(&(z->bh));

    //Get a keg from kegs zone.
    keg_t *k = zone_alloc(&kegs_z, NULL, 0);
    if (!k) {
        return -1;
    }
    k->zone = z;
    LIST_INIT(&(k->full));
    LIST_INIT(&(k->partial));
    LIST_INIT(&(k->empty));
    z->keg = k;

    size_t nr_caches = get_caches_per_slab(za); 
    size_t bkt_items = 0;
    if (nr_caches) {
        bkt_items = 1ULL << ((sizeof(size_t) * 8) - __builtin_clzll(nr_caches));
        bkt_items=(bkt_items > BUCKET_CAPACITY)?BUCKET_CAPACITY:bkt_items;
    }
    else if(nr_caches == ENOSYS) {
        printk("KERNEL DOES NOT SUPPORT OFF PAGE SLAB HEADERS\n");
        hcf();
    }
    else
        bkt_items = 0;
    //We need pages to fill two buckets, therefore multiply by two.
    int nr_pages = 2*(bkt_items/nr_caches + ((bkt_items%nr_caches)?1:0));
    if (MEM_BOOTSTRAP()) {
        //int nr_pages = 1 + MIN_PAGES_FOR_BOOTSTRAP_ZONE;
        addr_t slb_pages[nr_pages];
        for (int pgcnt=0; pgcnt < nr_pages; pgcnt++) {
            GET_FREE_BP(slb_pages[pgcnt]);
            if (!slb_pages[pgcnt]) {
                printk("FAILED TO GET A BOOTSTRAP PAGE pg count : [%i]\n", pgcnt);
                hcf();
            }
            if (init_slab(k, &slb, (void*)slb_pages[pgcnt], za)) {
                printk("> INIT SLAB FAILED: %s\n", z->name);
                hcf();
            }
            LIST_INSERT_HEAD(&(z->keg->full), slb, slbent);
        }
    }
    else {
        //Get a page from page allocator, we are no longer in bootstrap mode.
        //TODO: We might have to change the number of pages (currently set to 1)
        //we allocate here once we add support to off-page slab headers.
        vmem_addr_t pg_addr  = vmem_alloc(vmem_pg_allocator, nr_pages, VM_BESTFIT);
        if (pg_addr) {
            int i=0;
            for (; i<nr_pages; i++) {
                if (init_slab(k, &slb, (void*)((addr_t)(pg_addr + (i*za->target_pgsz))), za)) {
                    printk(">> INIT SLAB FAILED: %x\n", pg_addr + (i*za->target_pgsz));
                    hcf();
                }
                LIST_INSERT_HEAD(&(z->keg->full), slb, slbent);
            }
        }
        else {
            //Memory could be severly fragmented. Try allocating page by page.
            int i=0;
            for (; i<nr_pages; i++) {
                pg_addr  = vmem_alloc(vmem_pg_allocator, 1, VM_BESTFIT);
                if (!pg_addr) {
                    printk("FAILED TO GET A FREE PAGE\n");
                }
                if (init_slab(k, &slb, (void*)pg_addr, za)) {
                    printk(">> INIT SLAB FAILED\n");
                    hcf();
                }
                LIST_INSERT_HEAD(&(z->keg->full), slb, slbent);
            }
        }
        //Set vmem page allocator for the zone
        zone_set_allocator_ext(z, alloc_ext, vmem_pg_allocator, VM_BESTFIT);
    }
    
    //Get memory for bucket items array
    addr_t bkt_items_ptr = 0;
    size_t bkt_items_size = bkt_items * MAX_BUCKETS * sizeof(addr_t);
    if (MEM_BOOTSTRAP() /*|| !KMALLOC_INITIALIZED()*/) {
        //Still booting kmalloc() defunct. Use boot pages.
        size_t nr_items_pages = (bkt_items_size/za->target_pgsz) + ((bkt_items_size%za->target_pgsz)?1:0);
        GET_FREE_NBP(bkt_items_ptr, nr_items_pages);
        if (!bkt_items_ptr) {
            printk("FAILED TO GET A BOOTSTRAP PAGE\n");
            hcf();
        }  
    }
    else {
        bkt_items_ptr = (addr_t)kmalloc(bkt_items_size);
        if (!bkt_items_ptr)
            return -1;
    }
    //Get buckets from buckets zone.
    for (size_t i=0; i<MAX_BUCKETS; i++) {
        bucket_t *bkt = zone_alloc(&buckets_z, NULL, 0);
        if (!bkt) {
            printk("Failed to allocate bucket from %s\n", buckets_z.name);
            break;
        }
        bkt->bitmap = 0;
        bkt->nr_items = bkt_items;
        bkt->nr_free = 0;
        bkt->obj = (addr_t*)(bkt_items_ptr + (addr_t)(i * bkt->nr_items * sizeof(addr_t))); 
        for (size_t j=0; j<bkt->nr_items; j++) {
            bkt->obj[j] = 0;
        }
        LIST_INSERT_HEAD(&(z->bh), bkt, bktent);
    }
        
    bucket_t *lbkt = LIST_FIRST(&(z->bh));
    LIST_REMOVE(&(z->bh), lbkt, bktent);
    z->new_bucket = lbkt;
    lbkt = LIST_FIRST(&(z->bh));
    LIST_REMOVE(&(z->bh), lbkt, bktent);
    z->old_bucket = lbkt;

    if (keg_fill_bucket(z->keg, z->old_bucket, z->flags) == BUCKET_FILL_FAILED) {
        printk("Zero Full-Slabs to fill buckets. This is not expected, looks like a bug.\n");
        hcf();
    }
    if (keg_fill_bucket(z->keg, z->new_bucket, z->flags) == BUCKET_FILL_FAILED) {
        printk("Zero Full-Slabs to fill buckets. This is not expected, looks like a bug.\n");
        hcf();
    }
    return 0;
}


int zone_constructor(void *mem, void *args) {
    mem = mem;
    args = args;
    return 0;
}

int zone_destructor(void *mem, void *args) {
    mem = mem;
    args = args;
    return 0;
}


void zone_set_allocator_ext(zone_t *zone, zone_alloc_ext zae, void* vmem, uint32_t flags) {
    if (!(zone && zone->keg))
        return;
    zone->keg->alloc_ext = zae;
    zone->keg->alloc_ext_flags = flags;
    zone->keg->alloc_ext_vmem = vmem;
}

void* zone_alloc(zone_t *zone, void *args, uint32_t flags) {
    args = args;    //TODO: Delete this line when we start using args
    flags = flags;  //TODO: Delete this line when we start using args
    //Search for zones bucket cache for an object
    if (!(zone->old_bucket && zone->new_bucket)) {
        return NULL;
    }
    //Look for old's bitmask
    void *obj = get_bucket_item(zone->old_bucket);
    if (!obj) { 
        obj = get_bucket_item(zone->new_bucket);
        if (obj) {
            bucket_t *bucket = zone->old_bucket;
            zone->old_bucket = zone->new_bucket;
            zone->new_bucket = bucket;
        }
        else {
            //Return the old bucket and bring in a new bucket
            //New becomes the old bucket, one that came last
            //from the Keg's bucket list becomes the new
            bucket_t *bucket = zone->old_bucket;
            zone->old_bucket = zone->new_bucket;
            zone->new_bucket = bucket;
            int ret = keg_fill_bucket(zone->keg, zone->new_bucket, flags);
            if (ret == BUCKET_FILL_PARTIAL || ret == BUCKET_FILL_FAILED) {
                //Get a page from vmem page allocator. Use zone->keg->alloc_ext
                //allocator, using zone->keg->alloc_ext_flags as flags argument. 
                //This allocator function pointer points to a vmem page allocator.
                //It returns a pointer to a page.
                addr_t page_addr = zone->keg->alloc_ext(zone->keg->alloc_ext_vmem,
                                    zone->keg->alloc_ext_flags);
                if (!page_addr) {
                    printk("Failed to allocate a page to fill the depleting keg from zone: %s.\
                         This should never happen!!!", zone->name);
                    hcf();
                }
                zone_args za;
                za.name = zone->name;
                za.size = zone->size;
                za.ocon = zone->ocon;
                za.odes = zone->odes;
                za.flags = zone->flags;
                za.target_pgsz = PAGE_SIZE;
                slab_t *slb = NULL;
                int ret = init_slab(zone->keg, &slb, (void*)page_addr, &za);
                if (ret < 0) {
                    printk("Slab init failed!!!");
                    hcf();
                }
                LIST_INSERT_HEAD(&(zone->keg->full), slb, slbent);
            }
            obj = get_bucket_item(zone->new_bucket);
        }
    }       
    return obj;
}


void* __attribute__((noinline)) get_bucket_item(bucket_t *bkt) {
    void *ret = NULL;
    if (bkt->bitmap) {
        int index = (sizeof(uint64_t) * 8) - __builtin_clzll(bkt->bitmap) - 1;      
        bkt->bitmap &= ~((1ULL << index));
        ret =  (void*)(bkt->obj[index]);
        bkt->obj[index] = 0;
        bkt->nr_free--;
    }
    return ret;
}


void zone_free(zone_t *zone, void *mem, uint32_t flags) {
    //TODO: Please implement
    flags = flags;
    mem = mem;
    zone = zone;
    return;
}


int keg_constructor(void *mem, void *args, uint32_t flags) {
    flags = flags;  //TODO: Delete when start using. 
    keg_args *ka = args;
    keg_t *k = mem;
    k->zone = ka->zone;
    LIST_INIT(&(k->full));
    LIST_INIT(&(k->partial));
    LIST_INIT(&(k->empty));
    return 0;
}



int __attribute__((noinline)) keg_destructor(void *mem, size_t size, void *args, uint32_t flags) {
    mem = mem;  //TODO: Delete when start using.
    size = size;    //TODO: Delete when start using.
    args = args;    //TODO: Delete when start using.
    flags = flags;  //TODO: Delete when start using.
    return 0;
}



int __attribute__((noinline)) bucket_constructor(void *mem, void *args, uint32_t flags) {
    bucket_args *ba = args;
    ba = ba;       //TODO: Delete when start using.
    flags = flags; //TODO: Delete when start using.
    bucket_t *bkt = mem;
    bkt->bitmap = 0;
    for (size_t i=0; i<bkt->nr_items; i++)
        bkt->obj[i] = 0;
    return 0;
}


/*
 * Fill bucket of a zone from a keg.
 */
int keg_fill_bucket(keg_t *keg, bucket_t *bkt, uint32_t flags) {
    //Try filling from partial list and the full list.
    slab_t *slb = NULL;
    slab_t slb_gap_fill;
    uint32_t item_count = 0;
    LIST_HEAD(slab_array, __slab__);
    struct slab_array *lists[] = {(struct slab_array*)(&(keg->partial)), (struct slab_array*)(&(keg->full))};
    //LIST_HEAD(,__slab__) *lists[] = {&(keg->partial), &(keg->full)};
    for (uint8_t list=0; list < 2; list++) {
        LIST_FOREACH(slb, lists[list] , slbent) {
            while (item_count < bkt->nr_items && slb->nr_free > 0) {
                int shift = 0;
                CTZ_BITSET(slb->bitmask, SLAB_BITMASK_SIZE, shift);
                bkt->obj[item_count] = (addr_t)(slb->page + (slb->size * shift)); 
                bkt->bitmap |= (1ULL << item_count);
                CLR_BIT(slb->bitmask, shift);
                slb->nr_free--;
                item_count++;
                bkt->nr_free++;
            }
            
            LIST_DUP_ENTRY(slb, &slb_gap_fill, slbent); 
            //Move this slab to empty list
            if ((list != PARTIAL_LIST) && !slb->nr_free) {
                #ifdef ZONE_MEM_DEBUG
                printk("full    => empty   (Slab: 0x%x, Zone: %s, Count: %u)\n", slb->page, keg->zone->name, slb->count);
                #endif //ZONE_MEM_DEBUG
                LIST_REMOVE(&(keg->full), slb, slbent);
                LIST_INSERT_HEAD(&(keg->empty), slb, slbent);
            }
            //Move this slab to partial list
            if ((list != PARTIAL_LIST) && slb->nr_free) {
                #ifdef ZONE_MEM_DEBUG
                printk("full    => partial (Slab: 0x%x, Zone: %s, Count: %u)\n", slb->page, keg->zone->name, slb->count);
                #endif //ZONE_MEM_DEBUG
                LIST_REMOVE(&(keg->full), slb, slbent);
                LIST_INSERT_HEAD(&(keg->partial), slb, slbent);
            }
            //Move this slab to empty list
            if (!slb->nr_free && (list == PARTIAL_LIST)) {
                #ifdef ZONE_MEM_DEBUG
                printk("partial => empty   (Slab: 0x%x, Zone: %s, Count: %u)\n", slb->page, keg->zone->name, slb->count);
                #endif //ZONE_MEM_DEBUG
                LIST_REMOVE(&(keg->partial), slb, slbent);
                LIST_INSERT_HEAD(&(keg->empty), slb, slbent);
            }
            if (slb->nr_free && (list == PARTIAL_LIST)) {
                #ifdef ZONE_MEM_DEBUG
                printk("partial => partial (Slab: 0x%x, Zone: %s, Count: %u)\n", slb->page, keg->zone->name, slb->count);
                #endif //ZONE_MEM_DEBUG
            }
            slb = &slb_gap_fill;
            if (item_count == bkt->nr_items) {
                goto done;
            }
        }
    }
    //TODO: If bucket is not full yet, then we need more slabs. Return -2 to indicate
    //that we should be called again after adding more slabs.
    if (item_count < bkt->nr_items) {
        flags = flags;
        //printk(">> %i | %i", item_count, bkt->nr_items);
        return BUCKET_FILL_PARTIAL; 
    }
    else if (item_count == 0){
        return BUCKET_FILL_FAILED;
    }
    done:
        return 0;
}


int __attribute__((noinline)) bucket_destructor(void *mem, void *args, uint32_t flags) {
    mem = mem;  //TODO: Delete when start using.
    args = args;    //TODO: Delete when start using.
    flags = flags;  //TODO: Delete when start using.
    return 0;
}


int __attribute__((noinline)) init_slab(keg_t *k, slab_t **slab_hdr, void *page, zone_args *zargs) {
    /*
     * Compute the number of caches fit into a pages. Minimum size allowed is
     * 64 bytes. 
     */
    if (!zargs) {
        return -1;
    }
    size_t size = (zargs->size < SLAB_SMALLEST_UNIT)?SLAB_SMALLEST_UNIT:zargs->size;
    size_t aligned_size = align(size);
    size_t nr_caches = get_caches_per_slab(zargs);
    
    size_t aligned_slab_hdr_size = align(sizeof(slab_t));

    *slab_hdr = (slab_t*)((page + (zargs->target_pgsz)) - aligned_slab_hdr_size);
    (*slab_hdr)->keg = k;
    (*slab_hdr)->page = page;
    (*slab_hdr)->nr_free = nr_caches;
    (*slab_hdr)->count = nr_caches;
    (*slab_hdr)->size = aligned_size;
    (*slab_hdr)->v_pgsz = zargs->target_pgsz;
    //Set bitmask starting from LSB.
    FILL_BITSET((*slab_hdr)->bitmask, SLAB_BITMASK_SIZE);
    if (zargs->ocon) {
        for (size_t i=0; i<nr_caches; i++) {
            zargs->ocon(page + (i * aligned_size), zargs->args);
        }
    }
    return 0;
}

/*
 * How many caches will fit into a page?
 */
size_t __attribute__((noinline)) get_caches_per_slab(zone_args *zargs) {
    size_t size = (zargs->size < SLAB_SMALLEST_UNIT)?SLAB_SMALLEST_UNIT:zargs->size;
    size_t aligned_size = align(size);
    size_t nr_caches = 0;
    
    size_t aligned_slab_hdr_size = align(sizeof(slab_t));
    if (aligned_size < (zargs->target_pgsz - aligned_slab_hdr_size)) {
        nr_caches = (zargs->target_pgsz - aligned_slab_hdr_size)/aligned_size;
    }
    else {
        //TODO: create a off page slab header for larger 
        return ENOSYS;
    }
    return nr_caches;
}

