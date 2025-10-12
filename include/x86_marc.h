#ifndef __X86_MARC_H__
#define __X86_MARC_H__

#include <cpuid.h>

//Supported Intel microarchitectures
#define MARC_UNKNOWN        0
#define MARC_NEHALEM        1
#define MARC_WESTMERE       2
#define MARC_SANDYBRIDGE    3
#define MARC_IVYBRIDGE      4
#define MARC_HASWELL        5
#define MARC_BROADWELL      6
#define MARC_SKYLAKE        7
#define MARC_PHI            8
#define MARC_KABYLAKE       9

#define NR_KNOWN_MARCS      10

static inline uint8_t get_cpu_marc() {
    extern cpuid_t cpuid_obj;
    uint32_t family =  (GET_CPU_FAMILY(cpuid_obj) << 16);
    uint32_t model = GET_CPU_MODEL(cpuid_obj);
    uint32_t marc_bits = family | model;
    switch (marc_bits) {
        case 0x6001a:
        case 0x6001e:
        case 0x6001f:
        case 0x6002e:
            return MARC_NEHALEM;
        case 0x60025:
        case 0x6002c:
        case 0x6002f:
            return MARC_WESTMERE;
        case 0x6002a:
        case 0x6002d:
            return MARC_SANDYBRIDGE;
        case 0x6003a:
        case 0x6003e:
            return MARC_IVYBRIDGE;
        case 0x6003c:
        case 0x6003f:
        case 0x60045:
        case 0x60046:
            return MARC_HASWELL;
        case 0x6003d:
        case 0x60047:
        case 0x6004f:
        case 0x60056:
            return MARC_BROADWELL;
        case 0x6004e:
        case 0x6005e:
            return MARC_SKYLAKE;
        case 0x6008e:
        case 0x6009e:
            return MARC_KABYLAKE;
        case 0x60057:
            return MARC_PHI;
        default:
            return MARC_UNKNOWN;
    }
}

#endif //__X86_MARC_H__

