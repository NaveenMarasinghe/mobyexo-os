#ifndef __APCI_H__
#define __ACPI_H__

#include <types.h>
#include <list.h>

#define RSDP_PTR_SIG     "RSD PTR "
#define MADT_SIG         "APIC"
#define NR_MADT_TYPES    8

typedef struct __rsdp_descriptor__ rsdp_desc_t;
typedef struct __sdt_header__ sdt_header_t;

typedef struct __madt__ madt_t;
typedef struct __madt_rec_header__ madt_rec_header_t;

typedef struct __fadt__ fadt_t;
typedef struct __generic_addr_struct__ generic_addr_struct_t;

typedef struct __acpi__ acpi_t;
typedef struct __acpi_apic__ acpi_apic_t;


//ACPI memory mapped stuff...

struct __rsdp_descriptor__ {
    char signature[8];
    uint8_t checksum;
    char OEMID[6];
    uint8_t rev;
    uint32_t rsdt_addr;
    uint32_t length;
    uint64_t xsdt_addr;
    uint8_t ext_checksum;
    uint8_t reserved[3];
} __attribute__ ((packed));

struct __sdt_header__ {
    char signature[4];
    uint32_t length;
    uint8_t rev;
    uint8_t checksum;
    char OEMID[6];
    char OEM_table_id[8];
    uint32_t OEM_rev;
    uint32_t creator_id;
    uint32_t creator_rev;
} __attribute__ ((packed));


struct __madt__ {
    sdt_header_t madt_header;
    uint32_t lapic_addr;
    uint32_t flags;
} __attribute__ ((packed));


struct __madt_rec_header__ {
    uint8_t type;
    uint8_t rec_len;
} __attribute__ ((packed));

typedef struct __madt_rec_type0__ madt_lapic_t;
struct __madt_rec_type0__ {
    uint8_t apic_cpu_id;
    uint8_t apic_id;
    uint32_t flags;
} __attribute__ ((packed));

typedef struct __madt_rec_type1__ madt_ioapic_t;
struct __madt_rec_type1__ {
    uint8_t io_apic_id;
    uint8_t reserved;
    uint32_t io_apic_addr;
    uint32_t global_sys_intr_base;
} __attribute__ ((packed));

typedef struct __madt_rec_type2__ madt_intr_overrides_t;
struct __madt_rec_type2__ {
    uint8_t bus_source;
    uint8_t irq_source;
    uint32_t global_sys_intr;
    uint16_t flags;
} __attribute__ ((packed));


typedef struct __madt_rec_type4__ madt_nmi_sources_t;
struct __madt_rec_type3__ {
    uint16_t flags;
    uint32_t global_sys_intr;
} __attribute__ ((packed));


typedef struct __madt_rec_type4__ madt_lapic_nmi_t;
struct __madt_rec_type4__ {
    uint8_t apic_cpu_id;
    uint16_t flags;
    uint8_t lint;
} __attribute__ ((packed));

typedef struct __madt_rec_type5__ madt_lapic_override_t;
struct __madt_rec_type5__ {
    uint8_t reserved;
    uint32_t long_mode_lapic_addr;
} __attribute__ ((packed));


struct __madt_rec__ {
    madt_rec_header_t *header;
    LIST_ENTRY(__madt_rec__) entry;
};

struct __acpi_apic__ {
    madt_t *madt;
    LIST_HEAD(, __madt_rec__) madt_recs[NR_MADT_TYPES];
};

struct __acpi__ {
    rsdp_desc_t *rsdp;
    sdt_header_t *sdt_start;
    acpi_apic_t apic;
};

struct __generic_addr_struct__
{
  uint8_t addr_space;
  uint8_t bit_width;
  uint8_t bit_offset;
  uint8_t access_size;
  uint64_t addr;
};

struct __fadt__
{
    sdt_header_t fadt_header;
    uint32_t firmware_ctrl;
    uint32_t dsdt;
 
    uint8_t  reserved;
 
    uint8_t  pref_pwr_mgmt_prof;
    uint16_t sci_intr;
    uint32_t smi_cmd_port;
    uint8_t  acpi_enable;
    uint8_t  acpi_disable;
    uint8_t  s4_bios_req;;
    uint8_t  pstate_ctrl;
    uint32_t pm1a_event_blk;
    uint32_t pm1b_event_blk;
    uint32_t pm1a_ctrl_blk;
    uint32_t pm1b_ctrl_blk;
    uint32_t pm2_ctrl_blk;
    uint32_t pm_tmr_blk;
    uint32_t gpe0_blk;
    uint32_t gpe1_blk;
    uint8_t  pm1_event_len;
    uint8_t  pm1_ctrl_len;
    uint8_t  pm2_ctrl_len;
    uint8_t  pm_tmr_len;
    uint8_t  gpe0_len;
    uint8_t  gpe1_len;
    uint8_t  gpe1_base;
    uint8_t  cstate_ctrl;
    uint16_t wrst_c2_lat;
    uint16_t wrst_c3_lat;
    uint16_t flush_size;
    uint16_t flush_stride;
    uint8_t  duty_offset;
    uint8_t  duty_width;
    uint8_t  day_alrm;
    uint8_t  mnth_alrm;
    uint8_t  century;
 
    // ACPI 2.0+
    uint16_t boot_arch_falgs;
 
    uint8_t  reserved_2;
    uint32_t flags;
 
    generic_addr_struct_t rst_reg;
 
    uint8_t  rst_val;
    uint8_t  reserved_3[3];
 
    // ACPI 2.0+
    uint64_t  __firmware_ctrl;
    uint64_t  __dsdt;
 
    generic_addr_struct_t __pm1a_event_blk;
    generic_addr_struct_t __pm1b_event_blk;
    generic_addr_struct_t __pm1a_ctrl_blk;
    generic_addr_struct_t __pm1b_ctrl_blk;
    generic_addr_struct_t __pm2_ctrl_blk;
    generic_addr_struct_t __pm_tmr_blk;
    generic_addr_struct_t __gpe0_blk;
    generic_addr_struct_t __gpe1_blk;
};


#define LAPIC_STRUCT                0
#define IOAPIC_STRUCT               1
#define INTR_SRC_OVERIDE_STRUCT     2
#define NMI_SRC_STRUCT              3
#define LAPIC_NMI_STRUCT            4
#define LAPIC_ADDR_OVERIDE_STRUCT   5

//MADT LAPIC
#define MADT_ADD_LAPIC(a, s)\
    LIST_INSERT_TAIL(&(a.apic.madt_recs[LAPIC_STRUCT]), s, entry)

#define MADT_LAPIC_LIST(a)\
    a.apic.madt_recs[LAPIC_STRUCT]

#define MADT_LAPIC(h)\
    (madt_lapic_t*)((addr_t)h + sizeof(madt_rec_header_t))

//MADT IOAPIC
#define MADT_ADD_IOAPIC(a, s)\
    LIST_INSERT_TAIL(&(a.apic.madt_recs[IOAPIC_STRUCT]), s, entry)

#define MADT_IOAPIC_LIST(a)\
    a.apic.madt_recs[IOAPIC_STRUCT]

#define MADT_IOAPIC(h)\
    (madt_ioapic_t*)((addr_t)h + sizeof(madt_rec_header_t))

//MADT INTERRUPT SOURCE OVERRIDES 
#define MADT_ADD_INTR_SRC_OVERIDE(a, s)\
    LIST_INSERT_TAIL(&(a.apic.madt_recs[INTR_SRC_OVERIDE_STRUCT]), s, entry)

#define MADT_INTR_SRC_OVERIDES_LIST(a)\
    a.apic.madt_recs[INTR_SRC_OVERIDE_STRUCT]

#define MADT_INTR_SRC_OVERIDE(h)\
    (struct __madt_rec2__*)((addr_t)h + sizeof(madt_rec_header_t))

//MADT NMI SOURCES
#define MADT_ADD_NMI_SRC(a, s)\
    LIST_INSERT_TAIL(&(a.apic.madt_recs[NMI_SRC_STRUCT]), s, entry)

#define MADT_NMI_SRC_LIST(a)\
    a.apic.madt_recs[NMI_SRC_STRUCT]

#define MADT_NMI_SRC(h)\
    (struct __madt_rec3__*)((addr_t)h + sizeof(madt_rec_header_t))

//MADT LAPIC NMI
#define MADT_ADD_LAPIC_NMI(a, s)\
    LIST_INSERT_TAIL(&(a.apic.madt_recs[LAPIC_NMI_STRUCT]), s, entry)

#define MADT_LAPIC_NMI_LIST(a)\
    a.apic.madt_recs[LAPIC_NMI_STRUCT]

#define MADT_LAPIC_NMI(h)\
    (struct __madt_rec4__*)((addr_t)h + sizeof(madt_rec_header_t))

//MADT LAPIC ADDRESS OVERRIDE
#define MADT_ADD_LAPIC_ADDR_OVERIDE(a, s)\
    LIST_INSERT_TAIL(&(a.apic.madt_recs[LAPIC_ADDR_OVERIDE_STRUCT]), s, entry)

#define MADT_LAPIC_ADDR_OVERIDE_LIST(a)\
    a.apic.madt_recs[LAPIC_ADDR_OVERIDE_STRUCT]

#define MADT_LAPIC_ADDR_OVERIDE(h)\
    (struct __madt_rec5__*)((addr_t)h + sizeof(madt_rec_header_t))

#define IS_EDGE_TRIG(flags)\
    flags & 2

#define IS_LEVEL_TRIG(flags)\
    flags & 8

int init_acpi();

int MADT_get_record(uint8_t irq, madt_intr_overrides_t *ovr);


#endif //__ACPI_H__

