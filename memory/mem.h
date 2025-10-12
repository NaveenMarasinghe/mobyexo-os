#ifndef __MEM_H__
#define __MEM_H__

#include <types.h>
#include <page.h>
#include <module.h>
#include <boot/boot.h>

#ifdef LONGMODE
#define KMEM_WIRED_END          0x40000000      //Where kernel ends 1GiB
#else
#define KMEM_WIRED_END		0xc00000	//Where kernel end is 12MiB
#endif //LONGMODE

#define MIN_PMEM		0x80000000	//2GB
#define KB			1024

#define MEM_ALIGN(m, a)\
	(m += (a - (m % a)) % a)


extern void *bps;
extern void *bps_end;
extern uint8_t free_bp_map[];
extern uint32_t nr_bp_pages;

#define NR_BOOTSTRAP_PAGES 96

#define GET_BP_MAP_SIZE(__bp_pages__)\
	(__bp_pages__/8 + (__bp_pages__%8?1:0))

#define INIT_FREE_BP_MAP(__map__, __size__)\
	for(uint64_t __i__=0; __i__<__size__; __i__++) {__map__[__i__] = ~0;}

#define __GET_FREE_BP__(__pages__, __map__, __fp__, __size__)\
	for (uint64_t __i__=0; __i__<__size__; __i__++) {\
		/*printk("Get bootstrap map [%i] \n", __i__);*/\
		if ((__map__[__i__]) > 0) {\
			uint8_t __offset__ = __builtin_ctz(__map__[__i__]);\
			__map__[__i__] &= ~((uint8_t)1 << __offset__);\
			__fp__ =(addr_t)( __pages__ + (PAGE_SIZE * (__i__*(sizeof(__map__[0])*8) + __offset__)));\
			if((addr_t)(__fp__) >= (addr_t)(bps_end)) {\
			  printk("Warning!! page strides beyond bootstrap margin. map-idx : [%i] offset : [%i]\n", __i__ , __offset__);\
			}\
			/*printk("==== Get bootstrap map [%i] offset [%i] Done !!\n", __i__, __offset__);*/\
			break;\
		}\
		__fp__ = (addr_t)0;\
	}

#define GET_FREE_BP(__ptr__)\
	__GET_FREE_BP__(bps, free_bp_map, __ptr__, GET_BP_MAP_SIZE(nr_bp_pages))

#define GET_FREE_NBP(__ptr__, __nr_pages__)\
	for (uint64_t i=0; i < __nr_pages__; i++)\
		if (i==0) {\
			__GET_FREE_BP__(bps, free_bp_map, __ptr__, GET_BP_MAP_SIZE(nr_bp_pages))\
		}\
		else {\
			addr_t __fp__;\
			__GET_FREE_BP__(bps, free_bp_map, __fp__, GET_BP_MAP_SIZE(nr_bp_pages))\
			__fp__ = __fp__;\
		}
			

#define __IS_BP__(__pg__, __bps__, __size__)\
	(__pg__ >= __bps__ && __pg__ <  (__bps__ + (PAGE_SIZE * __size__)))?1:0;

#define IS_BP(__ptr__)\
	__IS_BP__(__ptr__, bps, nr_bp_pages)

#define __RELEASE_FREE_BP__(__pages__, __map__, __up__, __size__)\
	uint64_t __upi__ = (__up__ - (addr_t)__pages__)/PAGE_SIZE;\
	if (__upi__ < __size__) {\
		uint64_t __pgalign__ = __upi__/(sizeof(__map__[0]) * 8);\
		uint64_t __pgofft__ = __upi__%(sizeof(__map__[0]) * 8);\
		__map__[__pgalign__] |= ((uint8_t)1 << __pgofft__);\
	}

#define RELEASE_FREE_BP(__ptr__)\
	__RELEASE_FREE_BP__(bps, free_bp_map, __ptr__, __br_bp_pages)

extern uint8_t boot_flag;
#define MEM_BOOTSTRAP()\
	boot_flag

/*
 * Initialize raw physical memory with upper bound and a head.
 */
int mem_startup(const void*);

struct __mem_startup_module_data__;
typedef struct __mem_startup_module_data__ mem_startup_module_data_t;

struct __mem_startup_module_data__ {
    multiboot_info_t** boot_info;
};

inline void* memcpy(char *dst, char *src, size_t n) {
    size_t c = 0;
    while (c < n) {
        *dst = *src;
        dst++;
        src++; 
        c++;
    }
    /*__asm__ __volatile__(
	    "mov %0, %%esi\n"
	    "mov %1, %%edi\n"
	    "mov %2, %%ecx\n"
	    "cld\n"
	    "rep movsb\n"
	    :
	    :"m"(dst), "m"(src), "m"(n));*/
    return dst;
}

inline void* memset(void *dst, uint8_t c, size_t n) {
    size_t cnt = 0;
    char *cdst = (char*)dst;
    while (cnt < n) {
        *cdst = c;
        cdst++;
        cnt++;
    }
    return dst;
}

#if defined (STAGE_0) || defined (NO_STAGE)
#define ADD_MEM_MODULE(name)                              \
    extern multiboot_info_t* mbinf;                       \
    mem_startup_module_data_t name##_mem_module_data = {  \
	&mbinf                                            \
    };                                                    \
    module_data_t name##_module_data = {                  \
	"/sys/memory/" #name,                             \
        &name##_mem_module_data,                          \
        mem_startup                                       \
    };                                                    \
    ADD_MODULE(name, KINIT_GROUP_KSERVICES, KINIT_ORDER_SECOND, &name##_module_data)
#endif //STAGE_0

#ifdef STAGE_1
#define ADD_MEM_MODULE(name)                              \
    mem_startup_module_data_t name##_mem_module_data = {  \
	NULL                                              \
    };                                                    \
    module_data_t name##_module_data = {                  \
	"/sys/memory/" #name,                             \
        &name##_mem_module_data,                          \
        mem_startup                                       \
    };                                                    \
    ADD_MODULE(name, KINIT_GROUP_KSERVICES, KINIT_ORDER_SECOND, &name##_module_data)
#endif //STAGE_1
#endif //__MEM_H__

