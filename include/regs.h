#ifndef __REGS_H__
#define __REGS_H__

#include <types.h>
#include <cpuid.h>
#include <util.h>

struct __x86_regs__;
typedef struct __x86_regs__ x86_regs_t;


struct __x86_regs__ {
    int32_t ip;
    int32_t sp;
    int32_t bp;
    int32_t ax;
    int32_t bx;
    int32_t cx;
    int32_t dx;
    int32_t si;
    int32_t di;
    int32_t flags;
} __packed __aligned(4);

struct __x86_64_regs__;
typedef struct __x86_64_regs__ x86_64_regs_t;

struct __x86_64_regs__ {
    int64_t ip;
    int64_t sp;    //8
    int64_t bp;    //10
    int64_t ax;    //18
    int64_t bx;    //20
    int64_t cx;    //28
    int64_t dx;    //30
    int64_t si;    //38
    int64_t di;    //40
    int64_t flags; //48
    int64_t r[8];
} __packed __aligned(8);

//inline x86_regs_t x86_regs_save(){}


#endif //__REGS_H__

