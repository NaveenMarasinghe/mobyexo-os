#ifndef __MALLOC_H__
#define __MALLOC_H__

#include <types.h>
#include <errno.h>
#include <util.h>
#include <zone.h>

/*
 * Allocate a wired page range of size starting 
 * from wired_head
 */
addr_t wired_arena_alloc(size_t size, uint16_t flag, uint16_t *err);

/*
 * Initialize kmalloc, power of 2 allocation zones.
 */
int init_kmalloc(zone_alloc_ext zae, void* vmem, uint32_t flags);

/*
 * Allocate size bytes in kernel heap.
 */ 
void* kmalloc(size_t size);

void kfree(void *ptr);

extern uint8_t kmalloc_flag;
#define KMALLOC_INITIALIZED()\
	kmalloc_flag

#endif //__MALLOC_H__

