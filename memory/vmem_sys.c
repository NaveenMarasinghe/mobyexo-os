#include <vmem_sys.h>
#include <malloc.h>
#include <printk.h>
#include <util.h>
#include <string.h>
#include <mem.h>
#include <zone.h>

addr_t alloc_ext(void *vmem, uint32_t flags);

extern zone_t *vmem_z;

char *bt_zone_name = "Boundary Tags Zone";

vmem_t* vmem_create(char *name, vmem_addr_t base, vmem_size_t size, vmem_size_t quantum, 
            vmem_size_t max, uint16_t flags, uint16_t *err) {
    *err = 0;
    if (!size) {
        *err = EINVAL;
        return NULL;
    }

    if (!quantum || !max) {
        *err = EINVAL;
        return NULL;
    }
    //First segment in freelist[n] where size = 2^n
    uint32_t fl_idx = MSB64(size);
    if (fl_idx >= NR_FREE_LIST_ENTRIES) {
        *err = EINVAL;
        return NULL;
    }
        
    vmem_t *v = zone_alloc(vmem_z, NULL, 0);    
    if (!v) {
        return NULL;
    }
    v->bt_zone = create_zone(bt_zone_name, sizeof(bound_tag_t), create_bound_tag, NULL, 0);
    zone_set_allocator_ext(v->bt_zone, alloc_ext, v, VM_BESTFIT | VMEM_USE_RESERVE); 
    v->quantum = quantum;
    v->max = max;
    v->size = size;
    v->flags = flags;
    v->inuse = 0;
    v->name = name;
    //Fill bt_cache to be used by alloc_ext() with VMEM_USE_RESERVE flag.
    fill_bt_cache(v, zone_alloc, v->bt_zone, NULL, 0);
    LIST_INIT(&(v->bt_head));

    for (int i=0; i<NR_FREE_LIST_ENTRIES; i++) {
        LIST_INIT(&(v->fl[i].bt)); 
    }
    
    bound_tag_t *init_bt = zone_alloc(v->bt_zone, NULL, 0);
    init_bt->arena_ptr = base;
    init_bt->size = size;
    //Segment list insertion
    LIST_INSERT_HEAD(&(v->bt_head), init_bt, btent);
    //Free list insertion
    LIST_INSERT_HEAD(&((v->fl[fl_idx]).bt), init_bt, grpent);
    
    //Allocate arena
    v->arena = base;
    if (!v->arena) {
        //TODO: destroy_vmem();
        return NULL;
    }
    return v;
}


vmem_addr_t vmem_alloc(vmem_t *vmem, uint64_t size, uint16_t flags) {
    //TODO: Implement VM_BESTFIT, VM_INSTANTFIT and VM_NEXTFIT
    /*
     * Get free list at the indexed to MSB of size 
     */
    if (!size || !vmem)
        return 0;
    //((64 - number of leading zeros) - 1)
    bound_tag_t *free_bt = NULL;
    uint32_t freelist_idx = MSB64(size);
    if (flags & VM_BESTFIT) {
        //TODO: Move this to an inline function
        for (int i=freelist_idx; i<NR_FREE_LIST_ENTRIES; i++) {
            free_bt = LIST_FIRST(&(vmem->fl[i].bt));
            if (!free_bt) {
                continue;
            }
            else {
                LIST_REMOVE(&((vmem->fl[i]).bt), free_bt, grpent);
                break;
            }
        }
    }
    else {
        return 0;
    }
    if (free_bt) {
        uint64_t rsize = free_bt->size - size;
        if (rsize > 0) {
            vmem_addr_t bt_start = free_bt->arena_ptr;
            free_bt->arena_ptr += (size * PAGE_SIZE);
            free_bt->size = rsize;
            int ridx = MSB64(rsize);
            //Free list insertion
            LIST_INSERT_HEAD(&((vmem->fl[ridx]).bt), free_bt, grpent);
            bound_tag_t *rbt = NULL; 
            if (flags & VMEM_USE_RESERVE) {
                //get bt from cache
                rbt = get_bt_from_cache(vmem);
                if (!rbt)
                    return 0;
            }
            else {
                rbt = zone_alloc(vmem->bt_zone, NULL, 0);
                if (!IS_BT_CACHE_FULL(vmem)) {
                    fill_bt_cache(vmem, zone_alloc, vmem->bt_zone, NULL, 0);
                }
            } 
            rbt->arena_ptr = bt_start;
            rbt->size = size;
            //Segment list insertion
            LIST_INSERT_HEAD(&(vmem->bt_head), rbt, btent);
            //TODO: Move rbt boundary tag to allocated hash list
            return rbt->arena_ptr;
        }
        //TODO: Move this boundary tag to allocated hash list
        return free_bt->arena_ptr;
    }
    else {
        return 0;
    }
}


vmem_t* start_vmem_sys(char *name, uint64_t size, uint64_t quantum, uint16_t *err, arena_alloc_fn alloc_fn, 
            uint16_t alloc_flags) {
    alloc_flags = alloc_flags; //TODO: Remove once we use aloc_flags
    vmem_addr_t base = alloc_fn(size, 0, err);
    if (!base) {
        return NULL;
    }
    vmem_t *v = vmem_create(name, base, size, quantum, 256 * quantum, 
                0, err);
    return v;
}

int create_bound_tag(void *mem, void *args) {
    bound_tag_args_t *bt_args = (bound_tag_args_t*)args;    
    bt_args = bt_args; //TODO: Remove this as soon as we start using this value.
    if (!bt_args)
        return -1;
    bound_tag_t *bt = (bound_tag_t*)mem;
    if (bt_args) {
        //Do some initialization here...
    } 
    bt->arena_ptr = 0;
    bt->size = 0;
    return 0;
}

addr_t alloc_ext(void *vmem, uint32_t flags) {
    //Allocate a page using btag reserve
    //flags must have either VM_BESTFIT, VM_INSTANTFIT or VM_NEXTFIT
    if (!(flags & (VM_BESTFIT | VM_INSTANTFIT | VM_NEXTFIT)))
        return 0;
    return vmem_alloc(vmem, 1, flags);
}

