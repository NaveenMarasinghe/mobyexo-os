#ifndef __UTIL_H__
#define __UTIL_H__

#include <types.h>

#define UINT64_MAX_DEC_DIGITS   0x13
#define UINT64_MAX_HEX_DIGITS   0x10
#define DEC_BASE        0xa
#define HEX_BASE        0x10

#define __X86_32__  0
#define __X86_64__  1

#define __packed    __attribute__((__packed__))
#define __used      __attribute__((__used__))
#define __aligned(x)    __attribute__((__aligned__(x)))
#define __section(x)    __attribute__((__section__(x)))
#define __global(sym)   __asm__(".global " #sym)

#define CONCAT(x,y) x ## y


/**
 *  Registers for 64 bit X86 calling convention.
 *  First 6 args are passed on registers rdi, rsi,
 *  rdx, rcx, r8, r9 respectively. Starting from
 *  7th argument everything goes on stack as usual.
 */

struct __callstack_64;
typedef struct __callstack_64 callstack_64;

struct __x86_64_regmap {
    uint64_t rdi;
    uint64_t rsi;
    uint64_t rdx;
    uint64_t rcx;
    uint64_t r8;
    uint64_t r9;
    uint64_t rsp;
} __packed __aligned(8);

struct __callstack_64 {
    struct __x86_64_regmap reg_map;      
    addr_t first_arg;
    int8_t  next;
};


#define __get_callstack_64__(regs) \
        __asm__("movq %%rdi, %0" : "=r" (regs.reg_map.rdi)); \
        __asm__("movq %%rsi, %0" : "=r" (regs.reg_map.rsi)); \
        __asm__("movq %%rdx, %0" : "=r" (regs.reg_map.rdx)); \
        __asm__("movq %%rcx, %0" : "=r" (regs.reg_map.rcx)); \
        __asm__("movq %%r8, %0" : "=r" (regs.reg_map.r8)); \
        __asm__("movq %%r9, %0" : "=r" (regs.reg_map.r9)); \
        regs.first_arg = (addr_t)&regs.reg_map;\
        regs.reg_map.rsp = (uint64_t)__builtin_frame_address (0) + 8; \
    regs.next = -8

/**
 *  Everything passed on stack.
 */

typedef struct __callstack_32 {
        addr_t first_arg;
    uint8_t next;
} callstack_32;


#define __get_callstack_32__(regs) \
        regs.first_arg = (addr_t)__builtin_frame_address (0); \
    regs.next = 4;


#if defined(__x86_64__)
inline addr_t __get_next_arg__(callstack_64 *regs) {
    regs->next += 8;
    if (regs->next <= 40) {
        return (regs->first_arg + regs->next);
    }
    else {
        return regs->reg_map.rsp + (regs->next%40);
    }
}
#else
inline addr_t  __get_next_arg__(callstack_32 *regs){
    return (regs->first_arg + (regs->next += 0x4));
}
#endif //__x86_64__

#define itoa_dec(i, str) itoa_nbase(i, str, DEC_BASE)

#define itoa_hex(i, str) itoa_nbase(i, str, HEX_BASE)

#define ptrtoa_hex(i, str) itoa_nbase(i, str, HEX_BASE)

inline char* itoa_nbase(uint64_t i, char *str, uint8_t base) {
    if (!str)
        return NULL;
    uint8_t max_digits = 0;
        char digit_tbl[] = {'0', '1', '2', '3', '4',
                    '5', '6', '7', '8', '9',
                    'a', 'b', 'c', 'd', 'e',
                    'f'};
    switch (base) {
        case 0x10:
            max_digits = UINT64_MAX_HEX_DIGITS;
            break;
        case 0xa:
            max_digits = UINT64_MAX_DEC_DIGITS;
            break;
        default:
            break;
    }
        uint8_t pow = 0x0;
        uint8_t mod = 0x0;
        str[max_digits] = 0x0;
        for (; pow < max_digits; pow++) {
                mod = i%base;
                str[(max_digits - 0x1) - pow] = digit_tbl[mod];
                i = i/base;
                if (i == 0)
                        break;
        }
        char *ret = &str[(max_digits - 0x1) - pow];
    uint8_t cnt = 0; 
    for (; &str[cnt] < ret; cnt++) 
        str[cnt] = digit_tbl[0];
    return ret;
}


inline void outb(const uint8_t val, const uint16_t port) {
    __asm__ __volatile__("outb %0,%1" :: "a" (val), "dN" (port));
}
    
inline uint8_t inb(const uint16_t port) {
    uint8_t val;
    __asm__ __volatile__("inb %1,%0" : "=a"(val) : "dN"(port));
    return val;
}

inline void io_delay() {
    uint16_t delay = 0x80;
    __asm__ __volatile__("outb %%al, %0" :: "dN"(delay));
}

inline void delay(uint64_t c) {
    while(c-- > 0)
        io_delay();
}

inline void hcf() {
    __asm__ __volatile__("cli\n hlt");
}

inline void cli() {
    __asm__ __volatile__("cli\n");
}

inline void sti() {
    __asm__ __volatile__("sti\n");
}

inline size_t align(size_t v) {
#ifdef LONGMODE
    return ((v + 7)/8)*8;
#else
    return ((v + 3)/4)*4;
#endif //LONGMODE
}

#define MSB64(i) \
    (((8 * sizeof(uint64_t)) - __builtin_clzll(i)) - 1)

#define MSB32(i) \
    (((8 * sizeof(uint32_t)) - __builtin_clz(i)) - 1)

#define BARRIER() asm volatile("" ::: "memory")


#endif //__UTIL_H__

