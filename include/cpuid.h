#ifndef __CPUID_H__
#define __CPUID_H__

#include <util.h>
#include <types.h>
#include <module.h>

struct __cpuid__;
typedef struct __cpuid__ cpuid_t;


#define GET_CPU_STEPPING(id)\
    id.info & 0xf

#define GET_CPU_FAMILY(id)\
    (((id.info & (0xf << 8)) >> 8) == 0xf)?(((id.info & (0xf << 8)) >> 8) + ((id.info & (0xff << 20)) >> 20)):((id.info & (0xf << 8)) >> 8)

#define GET_CPU_MODEL(id)\
    ((((id.info & (0xf << 8)) >> 8) == 0xf) || (((id.info & (0xf << 8)) >> 8) == 0x6))?\
    ((id.info & (0xf << 4)) >> 4) + (((id.info & (0xf << 16)) >> 16)<<4):\
    ((id.info & (0xf << 4)) >> 4)

#define GET_CPU_TYPE(id)\
    (id.info & (0x3 << 12) >> 12)

#define GET_MAXPHYADDR(id)\
    (id.addr_sizes > 0)?(id.addr_sizes & 0xff):((id.features[1] & (1 << 6))?36:32)

#define IS_TSC(id)\
    (id.features[1] & (1<<4))?1:0

#define IS_INVAR_TSC(id)\
    (id.features[1] & (1<<4))?1:0

/**
  * 0 if falg is not set in cpu.
  * Not 0 if flag is set.
  */
#define CPU_IS_SET(v, f)\
    v[f/8] & (1 << (f%8))

#define CPU_HAS_CACHE_TLB_CAP(id, cap)\
    CPU_IS_SET(id.cache_tlb_flags, cap)

#define CPU_HAS_LONG_MODE(id)\
    0

#define x2APIC_DETECTED(id)\
    (id.features[0] & (1 << 21)) >> 21

#define APIC_DETECTED(id)\
    (id.features[1] & (1 << 9)) >> 9

#define SYSENTER_SUPPORTED(id)\
    (id.features[1] & (1 << 11)) >> 11

#define TSC_DETECTED(id)\
    (id.features[1] & (1 << 4))?1:0

#define INVAR_TSC_DETECTED(id)\
    (id.invariant_tsc & (1 << 8))?1:0


struct __cpuid__ {
    char vendor[13];
    uint32_t info;
    uint32_t features[2];     //feauture[0]=ecx, feature[1]=edx
    uint8_t cache_tlb_flags[32]; //bit corresponding to the feature number if set
    uint32_t max_ext_func_leaf;
    uint32_t max_func_leaf;
    uint32_t addr_sizes;
    uint32_t long_mode_probe;
    uint32_t invariant_tsc;
    uint32_t tsc_bclk_ratio;
    uint32_t bclk_hz;
    uint32_t core_base_freq_mhz;
    uint32_t core_max_freq_mhz;
    uint32_t bus_freq_mhz;
};

inline int cpuid_supported() {
#if defined(__i386)
    uint32_t eflags1=0, eflags2=0;
    __asm__ __volatile__ (
	    "pushf\n"
	    "popl %%eax\n"
	    "movl %%eax, %0\n"
	    "xorl $0x00200000, %%eax\n"
	    "pushl %%eax\n"
	    "popf\n"
	    "pushf\n"
	    "popl %%eax\n"
	    "movl %%eax,%1\n"
	    "pushl %%eax\n"
	    "popf\n"
	    :"=g"(eflags1),"=g"(eflags2)
	    :
	    :"%eax");
    return 0x00200000 & (eflags1 ^ eflags2);
#elif defined(__x86_64__)
    uint64_t eflags1=0, eflags2=0;
    __asm__ __volatile__ (
	    "pushfq\n"
	    "popq %%rax\n"
	    "movq %%rax, %0\n"
	    "xorq $0x00200000, %%rax\n"
	    "pushq %%rax\n"
	    "popfq\n"
	    "pushfq\n"
	    "popq %%rax\n"
	    "movq %%rax,%1\n"
	    "pushq %%rax\n"
	    "popfq\n"
	    :"=g"(eflags1),"=g"(eflags2)
	    :
	    :"%rax");
    return 0x00200000 & (eflags1 ^ eflags2);

#endif
}


inline void read_vendor_string(cpuid_t *id) {
    //Get vendor string
    __asm__ __volatile__ (
	    "leal %2, %%edi\n"
	    "cpuid\n"
	    "movl %%ebx, (%%edi)\n"
	    "movl %%edx, 4(%%edi)\n"
	    "movl %%ecx, 8(%%edi)\n"
	    :"=a"(id->max_func_leaf)
	    :"a"(0x0), "m"(id->vendor)
	    :"%edi", "%edx", "%ecx", "%ebx");
    __asm__ __volatile__ (
	    "cpuid\n"
	    :"=a"(id->max_ext_func_leaf)
	    :"a"(0x80000000)
	    );
    id->vendor[12] = '\0';
}

inline void read_cpu_info(cpuid_t *id) {
    //Get info and feature bits
    __asm__ __volatile__ (
	    "cpuid\n"
	    :"=a"(id->info), "=c"(id->features[0]), "=d"(id->features[1])
	    :"a"(0x1)
	    :);
}

inline void read_cache_tlb_flags(cpuid_t *id) {
    //Get cache and TLB falgs
    uint32_t regs[4];
    uint32_t valid_mask = 1<<31;
    uint8_t counter = 0, limit = 0;
    do {
	counter++;
        __asm__ __volatile__ (
	        "cpuid\n"
	        "mov  %%al, %0\n"
	        :"=X"(limit), "=a"(regs[0]), "=b"(regs[1]), "=c"(regs[2]), 
		 "=d"(regs[3])
	        :"a"(0x2));
	int i=0;
	for (;i < 4; i++) {
	    //Data is valid only if MSB is 0
	    if (valid_mask & regs[i]) {
		continue;
	    }
	    int j = 0;
	    int byte_mask = 0xff;
	    for (;j < 4; j++) {
		if (i == 0 && j == 0)
		    continue;
		uint8_t flag = (regs[i] & (byte_mask << j)) >> j;
		id->cache_tlb_flags[flag/8] |= 1 << (flag%8);
	    }
	}
    }while (counter < limit);
} 

inline void read_addr_sizes(cpuid_t *id) {
    if (id->max_ext_func_leaf >= 0x80000008) {
	__asm__ __volatile__ (
		"cpuid\n"
		:"=a"(id->addr_sizes)
		:"a"(0x80000008)
		);
    }
    else {
	id->addr_sizes = 0;
    }
}


inline void read_longmode_info(cpuid_t *id){
    if (id->max_ext_func_leaf < 0x80000001) {
        id->long_mode_probe = 0;
        return;
    }
    __asm__ __volatile__ (
	    "cpuid\n"
	    :"=d"(id->long_mode_probe)
	    :"a"(0x80000001)
	    );
}

inline void read_invariant_tsc(cpuid_t *id){
    if (id->max_ext_func_leaf < 0x80000007) {
        id->invariant_tsc = 0;
        return;
    }
    __asm__ __volatile__ (
	    "cpuid\n"
	    :"=d"(id->invariant_tsc)
	    :"a"(0x80000007)
	    );
}

inline void read_tsc_bclk_ratio(cpuid_t *id) {
    if (id->max_func_leaf < 0x15) {
        id->tsc_bclk_ratio = 0;
        id->bclk_hz = 0;
        return;
    }
    uint32_t a=0, b=0, c=0;
    __asm__ __volatile__ (
	    "cpuid\n"
	    :"=a"(a), "=b"(b), "=c"(c)
	    :"a"(0x15)
	    );
    id->tsc_bclk_ratio = (b & (0xffffffff))/(a & (0xffffffff));
    id->bclk_hz = c & (0xffffffff);
}

inline void read_core_frequency(cpuid_t *id) {
    if (id->max_func_leaf < 0x16) {
        id->core_base_freq_mhz = 0;
        id->core_max_freq_mhz = 0;
        id->bus_freq_mhz = 0;
        return;
    }
    uint32_t a=0, b=0, c=0;
    __asm__ __volatile__ (
	    "cpuid\n"
	    :"=a"(a), "=b"(b), "=c"(c)
	    :"a"(0x16)
	    );
    id->core_base_freq_mhz = (a & (0xffff));
    id->core_max_freq_mhz = (b & (0xffff));
    id->bus_freq_mhz = (c & (0xffff));
}

int cpuid(const void*);

struct __cpuid_module_data__;
typedef struct __cpuid_module_data__ cpuid_module_data_t;

struct __cpuid_module_data__ {
    cpuid_t *id;
};

#define ADD_CPUID_MODULE(name, obj)                   \
    cpuid_module_data_t name##_cpuid_module_data = {  \
	obj                                           \
    };                                                \
    module_data_t name##_module_data = {              \
	"/sys/cpu/cpuid",                             \
	&name##_cpuid_module_data,                    \
	cpuid                                         \
    };                                                \
    ADD_MODULE(name, KINIT_GROUP_KSERVICES, KINIT_ORDER_FIRST, &name##_module_data)

#endif //__CPUID_H__

