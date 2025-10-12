#ifndef __APIC_H__
#define __APIC_H__

#include <types.h>
#include <module.h>

#define APIC_ID_REG		0x02
#define APIC_VER_REG		0x03
#define APIC_TPR_REG		0x08
#define APIC_APR_REG		0x09
#define APIC_PPR_REG		0x0a
#define APIC_EOI_REG		0x0b
#define APIC_RRD_REG		0x0c
#define APIC_DST_REG		0x0d
#define APIC_DST_FMT_REG	0x0e
#define APIC_SPUR_INT_VEC_REG	0x0f
#define APIC_ISR_REGS		0x10
#define APIC_TMR_REGS		0x18
#define APIC_IRR_REGS		0x20
#define APIC_ERR_STAT_REG	0x28
#define APIC_LVT_CMI_REG	0x2f
#define APIC_ICR_REGS_LO	0x30
#define APIC_ICR_REGS_HI	0x31
#define APIC_LVT_TIMER_REG	0x32
#define APIC_LVT_THERM_REG	0x33
#define APIC_LVT_PERF_CNTR_REG	0x34
#define APIC_LVT_LINT0_REG	0x35
#define APIC_LVT_LINT1_REG	0x36
#define APIC_LVT_ERR_REG	0x37
#define APIC_TIMER_INIT_REG	0x38
#define APIC_TIMER_CURR_REG	0x39
#define APIC_TIMER_DIV_CFG_REG	0x3e

#define APIC_TIMER_ONESHOT      0x00000
#define APIC_TIMER_PERIODIC     0x20000
#define APIC_TIMER_DEADLINE     0x40000

#define APIC_TIMER_DIV_1    0b1011
#define APIC_TIMER_DIV_2    0b0000
#define APIC_TIMER_DIV_4    0b0001
#define APIC_TIMER_DIV_8    0b0010
#define APIC_TIMER_DIV_16   0b0011
#define APIC_TIMER_DIV_32   0b1000
#define APIC_TIMER_DIV_64   0b1001
#define APIC_TIMER_DIV_128  0b1010

#define APIC_MASK_INT       0x10000

#define APIC_READ_REG(regs, k) (apic_reg_t*)((regs)->apic_regs + k)
#define APIC_WRITE_REG(regs, k, v)\
    ((apic_reg_t*)((regs)->apic_regs + k))->data[0] = v.data[0]

struct __apic_reg__;
typedef struct __apic_reg__ apic_reg_t;

struct __apic_reg__ {
    uint32_t data[4];
} __packed;

struct __apic__;
typedef struct __apic__ apic_t;

struct __apic__ {
    uint32_t apic_base_addr;
    uint8_t apic_enabled;
    uint8_t is_bsp;
    apic_reg_t *apic_regs;
    uint8_t apic_mode;
    uint8_t version;
    uint8_t max_lvt_entry;
    uint32_t id;
};

int init_apic();
void setup_x2APIC_mode(apic_t *apic);
void setup_xAPIC_mode(apic_t *apic);


struct __apic_module_data__;
typedef struct __apic_module_data__ apic_module_data_t;

struct __apic_module_data__ {
        apic_t *apic;
};

#define ADD_APIC_MODULE(name, obj)                    \
    apic_module_data_t name##_apic_module_data = {    \
	obj                                           \
    };                                                \
    module_data_t name##_module_data = {              \
	"/sys/cpu/apic",                              \
	&name##_apic_module_data,                     \
	init_apic                                     \
    };                                                \
    ADD_MODULE(name, KINIT_GROUP_KSERVICES, KINIT_ORDER_SECOND, &name##_module_data)

#endif //__APIC_H__

