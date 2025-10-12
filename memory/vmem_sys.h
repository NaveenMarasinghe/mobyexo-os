/**********************************************************
 *      Segregated Best-Fit Physical Resource Allocator       *
 *      Wathsala Vithanage (wvithanage@gmail.com)         *
 **********************************************************/

#ifndef __VMEM_SYS_H__
#define __VMEM_SYS_H__

#include <page.h>
#include <zone.h>

#include <list.h>
#include <util.h>

// Maximum number of boundary tags to we need for a single 
// allocation.
#define MAXBTS  4

// Maximum number of free list entries.
#define NR_FREE_LIST_ENTRIES 64

// Number of pages requried to startup vmem allocator.
#define NR_VMEM_STARTUP_PAGES 1

//VM_BESTFIT: Find the smallest segment in freelist, if not get the smallest segment larger than n (n+1)
#define VM_BESTFIT (uint16_t)1<<0

//VM_INSTANTFIT: Get freelinst[n] if size is exactly 2^n. Else takes the first segment on freelist[n+1]
#define VM_INSTANTFIT (uint16_t)1<<1

//VM_NEXTFIT: Ignore the freelist and scan the segments to find the first segment that's not in use.
#define VM_NEXTFIT (uint16_t)1<<2

//VMEM_USE_RESERVE: Allocate boundary tags from bt_cache (reserved bts)
#define VMEM_USE_RESERVE	(uint16_t)1<<3
#define MAX_BOUNDARY_TAGS	4


typedef addr_t vmem_addr_t;
typedef size_t vmem_size_t;


struct __bound_tag__;
typedef struct __bound_tag__ bound_tag_t;

struct __free_list__;
typedef struct __free_list__ free_list_t;

struct __alloced_list__;
typedef struct __alloced_list__ alloced_list_t;

/**
 * Free list points to a list of starting adresses of
 * memory areas that contain at least N free contiguos
 * pages.
 */
struct __free_list__ {
	LIST_HEAD(,__bound_tag__) bt;
};


/**
 * A hash list of memory areas that are already allocated
 * hashed by the starting address of the area. Each area 
 * is a contiguosly allocated set of pages. 
 */ 
struct __alloced_list__ {
	LIST_HEAD(,__bound_tag__) bt;
};


/**
 * Boundries of set of free or allocated pages are represented 
 * by the address of the first page in the area and number of 
 * pages in the area.
 */
struct __bound_tag__ {
	LIST_ENTRY(__bound_tag__) grpent; //Group entry, points to the next boundary tag of matching size 
	LIST_ENTRY(__bound_tag__) btent; 	//Points to the next boundary tag in the boundary tag list
	vmem_addr_t arena_ptr;		//Pointer to the address in arena where boundary for this boundary tag start
	vmem_size_t  size;		//Size of the memory area bounded by this boundary tag
};


struct __bound_tag_args__;
typedef struct __bound_tag_args__ bound_tag_args_t;

struct __bound_tag_args__ {
};

/**
 * VMEM resource allocator.
 */

typedef vmem_addr_t (*arena_alloc_fn)(vmem_size_t size, uint16_t flags, uint16_t *err);
typedef void (*arena_free_fn)(vmem_addr_t addr);

struct __vmem__ {
	char *name;
	vmem_size_t quantum;
	vmem_size_t max;
	vmem_size_t size;

	free_list_t fl[NR_FREE_LIST_ENTRIES]; //Free list table
	//hash_list *hl;
	LIST_HEAD(,__bound_tag__) bt_head;     //Boundary tags list head.
	uint16_t flags;

	vmem_size_t inuse;
	vmem_addr_t arena;
	zone_t *bt_zone;			     //Zone for boundary tags
	bound_tag_t *bt_cache[MAX_BOUNDARY_TAGS];
	uint64_t bt_cache_map;
};


typedef struct __vmem__ vmem_t;


/**
 * Create a new vmem resource allocator.
 * name: Char name for this alocator.
 * size: size of the arena.
 * quantum: samllest unit we can allocate.
 * max: largest number of unit allocations we can do.
 * vmem_flags: flags to vmem create
 * err: vmem_create errno will be stored here
 */
vmem_t* vmem_create(char *name, vmem_addr_t base, vmem_size_t size,
			vmem_size_t quantum, vmem_size_t max,
			uint16_t flags, uint16_t *err);


/**
 * Destroy an vmem resource allocator.
 */
void vmem_destroy(vmem_t *vmem);


/**
 * Allocate resources from underlying arena.
 * vmem: vmem resource allocator.
 * size: Number of allocation units
 * flags: Various flags that we will add as we evolve
 * Return the address of the allocation.
 */
vmem_addr_t vmem_alloc(vmem_t *vmem, uint64_t size, uint16_t flags);

/*
 * Bootstrap vmem_sys memory allocator
 */
vmem_t* start_vmem_sys(char *name, uint64_t size, uint64_t quantum, uint16_t *err,
			arena_alloc_fn alloc_fn, uint16_t alloc_flags);

/*
 * Create a boundary tag
 */
int create_bound_tag(void *mem, void *args);

/*
 * Fill boundary tag cache of vmem.
 */
typedef void* (*zone_alloc_fn)(zone_t *zone, void *args, uint32_t flags);  

inline void fill_bt_cache(vmem_t *vmem, zone_alloc_fn zfunc, zone_t *z, void *args, uint32_t flags) {
	if (!vmem)
		return;
	uint64_t mask = (1 << (MAX_BOUNDARY_TAGS - 1));
	int counter;
	for (counter = MAX_BOUNDARY_TAGS - 1; counter >=  0; counter--) {
		if (!(mask & vmem->bt_cache_map)) {
			vmem->bt_cache[counter] = zfunc(z, args, flags);
			vmem->bt_cache_map |= mask;
		}
		mask >>= 1;
	} 
}

/*
 * Get a boundary tag from vmem's boundary tag cache.
 */
inline bound_tag_t* get_bt_from_cache(vmem_t *vmem) {
	if (!(vmem && vmem->bt_cache_map))
		return NULL;
	int idx = MSB64(vmem->bt_cache_map);
	vmem->bt_cache_map &= (~(1 << idx));
	return vmem->bt_cache[idx];
}

#define IS_BT_CACHE_FULL(vmem) \
	(vmem->bt_cache_map == (vmem->bt_cache_map | ((1 << MAX_BOUNDARY_TAGS) - 1)))

#endif //__VMEM_SYS_H__

