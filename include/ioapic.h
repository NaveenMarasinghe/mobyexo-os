#ifndef __IOAPIC_H__
#define __IOAPIC_H__

#include <types.h>

#define IOAPICID_REG          0x00
#define IOAPICVER_REG         0x01
#define IOAPICARB_REG         0x02

#define IOAPIC_FIX_DEL        0x000000
#define IOAPIC_LOWPRI_DEL     0x000001
#define IOAPIC_SMI_DEL        0x000002
#define IOAPIC_NMI_DEL        0x000004
#define IOAPIC_INIT_DEL       0x000005
#define IOAPIC_EXTINIT_DEL    0x000007

#define IOAPIC_PHY_DST        0x000000   //Physical desitnation
#define IOAPIC_LOG_DST        0x000800   //Logical destination

#define IOAPIC_DEL_RELAX      0x000000   //IRQ is relaxed, waiting on something or already processed by LAPIC
#define IOAPIC_DEL_STRICT     0x001000   //IRQ is sent to LAPIC but waiting to be delviered

#define IOAPIC_HI_POLARITY    0x000000   //Active high pin polarity
#define IOAPIC_LO_POLARITY    0x002000   //Active low pin polarity

#define IOAPIC_EDGE_TRIG      0x000000   //Edge triggered
#define IOAPIC_LEVEL_TRIG     0x008000   //Level triggered

#define IOAPIC_MASK_IRQ       0x010000   //Mask IRQ
#define IOAPIC_UNMASK_IRQ     0x000000   //Unmask IRQ


typedef struct __ioapic__ ioapic_t;

typedef uint64_t io_redirtab_t;

struct __ioapic__ {
    addr_t ioapic_base_addr;
    uint32_t io_apic_id;
    uint32_t global_system_interrtup_base;
    uint8_t nr_redir_entries;
    uint8_t version;
};

#define IOAPIC_WRITE(ioapic, reg, val)\
    *(volatile uint32_t*)((ioapic).ioapic_base_addr) = reg;\
    *(volatile uint32_t*)((ioapic).ioapic_base_addr + 0x10) = val;

#define IOAPIC_READ(ioapic, reg, val)\
    *(volatile uint32_t*)((ioapic).ioapic_base_addr) = reg;\
    val = *(volatile uint32_t*)((ioapic).ioapic_base_addr + 0x10);

#define IOAPIC_SET_REDIR_TAB(ioapic, irq, val)\
    IOAPIC_WRITE(ioapic, (0x10 + (irq*2)), (uint32_t)val);\
    IOAPIC_WRITE(ioapic, (0x11 + (irq*2)), (uint32_t)(val>>32))

int init_ioapic();

#endif //__IOAPIC_H__

