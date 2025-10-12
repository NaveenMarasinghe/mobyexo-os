#ifndef __BITSET_H__
#define __BITSET_H__

#include <memory/mem.h>

#define nr_bit_blocks(x,y)\
    (((x) + (y)-1)/(y))

#define DEFN_BITSET(v, n)                                     \
struct v {                                                    \
    uint64_t __bits__[nr_bit_blocks((n),sizeof(uint64_t)*8)]; \
}

#define FILL_BITSET(v, n) \
memset((char*)(v.__bits__), 0xff, n/8)

#define EMPTY_BITSET(v, n) \
memset((char*)(v.__bits__), 0x00, n/8)

#define SET_BIT(v,i) \
v.__bits__[((i)/(sizeof(uint64_t)*8))] |= (1ULL << ((i)%(sizeof(uint64_t)*8))) 

#define CLR_BIT(v,i) \
v.__bits__[((i)/(sizeof(uint64_t)*8))] &= ~(1ULL << ((i)%(sizeof(uint64_t)*8))) 

#define CTZ_BITSET(v, n, ctz)\
for (uint32_t __i=0; __i<(n)/(8*sizeof(uint64_t)); __i++) {\
    if (!(v.__bits__[__i])){                          \
        continue;                                     \
    }                                                 \
    else {                                            \
        ctz = (__builtin_ctzll(v.__bits__[__i]) +     \
              (__i * sizeof(uint64_t) * 8));          \
        break;                                        \
    }                                                 \
}


#define FFZ_BITSET(v, n, ffz)\
for (uint32_t __i=0; __i<(n)/(8*sizeof(uint64_t)); __i++) {\
    if ((v.__bits__[__i]) == 0xffffffffffffffff){     \
        continue;                                     \
    }                                                 \
    else {                                            \
        ffz = (__builtin_ffsll(~(v.__bits__[__i])));  \
        if (ffz) ffz--;                               \
        ffz += (__i * sizeof(uint64_t) * 8);          \
        break;                                        \
    }                                                 \
}

#endif //__BITSET_H__

