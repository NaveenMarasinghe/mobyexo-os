#ifndef __ZONE_H__
#define __ZONE_H__

#include <types.h>
#include <list.h>
#include <errno.h>
#include <mem.h>
#include <bitset.h>

#define MAX_BUCKETS		2
#define MAX_CACHES		8
#define BUCKET_CAPACITY     64

#define PARTIAL_LIST  0
#define FULL_LIST     1

#define GET_SLAB_HEADER(page)\
	(slab_t*)((page + (PAGE_SIZE)) - ((sizeof(slab_t)%sizeof(addr_t))?sizeof(slab_t):\
			sizeof(slab_t) + (sizeof(addr_t) - (sizeof(slab_t)%sizeof(addr_t)))));

#define MIN_PAGES_FOR_BOOTSTRAP_ZONE 3

#define BUCKET_FILL_PARTIAL -2
#define BUCKET_FILL_FAILED -1

#define SLAB_SMALLEST_UNIT 32

typedef int (*obj_construct)(void *mem, void *args);
typedef int (*obj_destruct)(void *mem, void *args);


struct __bucket__;
typedef struct __bucket__ bucket_t;

struct __zone__;
typedef struct __zone__ zone_t;

struct __slab__;
typedef struct __slab__ slab_t;

struct __keg__;
typedef struct __keg__ keg_t;

struct __zone_args__;
typedef struct __zone_args__ zone_args;

struct __bucket__ {
	LIST_ENTRY(__bucket__) bktent;
	uint64_t nr_items;
	uint64_t nr_free;
	uint64_t bitmap;
	addr_t *obj;
};


struct __zone__ {
	char *name;			//Name of this zone
	keg_t *keg;			//Keg
	size_t bucket_size;		//Bucket capacity
	LIST_HEAD(,__bucket__) bh;	//List of all the buckets we have
	size_t size;			//size of the objects allocated by this zone
	uint32_t flags;
	
	//Need two buckets to effciently handle allocs and frees
	bucket_t *new_bucket;
	bucket_t *old_bucket;
	obj_construct ocon;
	obj_destruct odes;

};


DEFN_BITSET(slab_bitmask, PAGE_SIZE/SLAB_SMALLEST_UNIT);

struct __slab__ {
	LIST_ENTRY(__slab__) slbent;
	void *page;
	uint64_t v_pgsz; // each slab has a virtual page size <= Actual Page size
	uint64_t nr_free;
	uint64_t count;
	size_t size;
	struct slab_bitmask bitmask;
	keg_t *keg;
};

/*
 * An extended allocator callback that can be passed into a zone. 
 * So that if could be invoked when keg fails to allocate slab for the zone. 
 * Primararly used by bt zone to allocate a page using reserved btags in vmem page allocator 
 *to guarantee that we do not run out of btags to allocate more btags.
 */
typedef addr_t (*zone_alloc_ext)(void* vmem, uint32_t flags);

struct __keg__ {	
	zone_t *zone;
	zone_alloc_ext alloc_ext;
	uint32_t alloc_ext_flags;
	void* alloc_ext_vmem;
	LIST_HEAD(,__slab__) full;
	LIST_HEAD(,__slab__) partial;
	LIST_HEAD(,__slab__) empty;
};


struct __zone_args__ {
	char *name;	
	size_t size;
	size_t target_pgsz;
	void *args;
	uint32_t flags;
	obj_construct ocon;
	obj_destruct odes;
};


/*
 * Create a zone with bootstrap pages for use to service allocation
 * requests before page allocator (vmem) starts up.
 */
int bootstrap_zones(uint32_t nr_pages);

zone_t* create_zone(char *name, size_t size, obj_construct ocon, obj_destruct odes, uint32_t flags);

/*
 * Provides resources to zone. (slabs, kegs and buckets).
 */
int zone_setup(void *mem, void *args);

int destroy_zone(zone_t *zone);

void* zone_alloc(zone_t *zone, void *args, uint32_t flags);

void zone_set_allocator_ext(zone_t *zone, zone_alloc_ext zae, void* vmem, uint32_t flags);

void zone_free(zone_t *zone, void *mem, uint32_t flags);

int zone_constructor(void *mem, void *args);

int zone_destructor(void *mem, void *args);

int keg_constructor(void *mem, void *args, uint32_t flags);

int keg_destructor(void *mem, size_t size, void *args, uint32_t flags);

int bucket_constructor(void *mem, void *args, uint32_t flags);

void* get_bucket_item(bucket_t *bkt);

int init_slab(keg_t *k, slab_t **slab_hdr, void *page, zone_args *za);

int keg_fill_bucket(keg_t *keg, bucket_t *bkt, uint32_t flags);

size_t get_caches_per_slab(zone_args *zargs);

#endif //__ZONE_H__

