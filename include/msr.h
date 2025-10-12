#ifndef __MSR_H__
#define __MSR_H__

#include <types.h>
#include <printk.h>

#define IA32_APIC_BASE_MSR   0x1b
#define IA32_SYSENTER_CS     0x174
#define IA32_SYSENTER_ESP    0x175
#define IA32_SYSENTER_EIP    0x176

#define EFER                 0xC0000080
#define EFER_LONG_MODE_MASK  0x100

//MSR_PLATFORM_INFO and bit fields
#define MSR_PLATFORM_INFO 0xce
#define MAX_NON_TURBO_RATIO 0xff00

inline uint64_t rdmsr(uint32_t msraddr) {
#if defined(__x86_64__) || defined(__i386) 
    uint32_t out[2];
    __asm__ __volatile__(
	    "rdmsr\n"
	    :"=a"(out[0]), "=d"(out[1])
	    :"c"(msraddr)
	    );
    return *(uint64_t*)out;
#endif 
}

inline void wrmsr(uint32_t msraddr, uint64_t value) {
#if defined(__x86_64__) || defined(__i386)
    uint32_t *out = (uint32_t*)&value;
    __asm__ __volatile__(
	    "wrmsr\n"
	    :
	    :"c"(msraddr), "a"(out[0]), "d"(out[1])
	    );
#endif
}

#endif //__MSR_H__

