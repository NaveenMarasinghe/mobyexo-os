#ifndef __DESCR_TBLS_H__
#define __DESCR_TBLS_H__

#include <types.h>
#include <util.h>

/*#if defined (__x86_64__)
#error "Compiled only for 32"
#endif*/
#define IDT_ENTRIES_NR		0x100
#define KERNEL_CS		0x8
#define KERNEL_DS		0x10
#define USER_CS         	0x18
#define USER_DS         	0x20
#define TSS			0x28
//Following order is required by REX.W (64bit mode) sysexit
#define REX_W_TSS		0x18
#define REX_W_USER_CS         	0x28
#define REX_W_USER_DS         	0x30

#define X86_64_GDTE_CS_VALUE	((uint64_t)1UL << 43 | (uint64_t)1UL << 44 | (uint64_t)1UL << 47 | (uint64_t)1UL << 53)

#define INTERRUPT_STACK_SIZE  0x1000
#define SYSCALL_STACK_SIZE    0x1000

struct __gdt_entry__{	  
    uint16_t limit_low;	
    uint16_t base_low;
    uint8_t  base_mid;
    uint8_t  access;
    uint8_t  flags;
    uint8_t  base_high;
} __packed;
typedef struct __gdt_entry__ gdt_entry_t;


struct __gdt__ {
    uint16_t  limit;
    addr_t  base;
} __packed __aligned(4096);
typedef struct __gdt__ gdt_t;

struct __idt32_entry__ {
    uint16_t handler_offset_low;
    uint16_t handler_cs;
    uint8_t  reserved;
    uint8_t  attr;
    uint16_t handler_offset_high;
} __packed;
typedef struct __idt32_entry__ idt32_entry_t;

struct __idt32__ {
    uint16_t  limit;
    addr_t  base;
} __packed __aligned(4096);
typedef struct __idt32__ idt32_t;

struct __idt64_entry__ {
    uint16_t offset_low;
    uint16_t cs;
    uint8_t  zero1;
    uint8_t  attr;
    uint16_t offset_middle;
    uint32_t offset_high;
    uint32_t zero2;
} __packed;
typedef struct __idt64_entry__ idt64_entry_t;

struct __idt64__ {
    uint16_t  limit;
    uint64_t  base;
} __packed __aligned(4096);
typedef struct __idt64__ idt64_t;

struct __tss32__ {
    uint32_t link;
    uint32_t esp0;
    uint32_t ss0;
    uint32_t esp1;
    uint32_t ss1;
    uint32_t esp2;
    uint32_t ss2;
    uint32_t cr3;
    uint32_t eip;
    uint32_t eflags;
    uint32_t eax;
    uint32_t ecx;
    uint32_t edx;
    uint32_t ebx;
    uint32_t esp;
    uint32_t ebp;
    uint32_t esi;
    uint32_t edi;
    uint32_t es;
    uint32_t cs;
    uint32_t ss;
    uint32_t ds;
    uint32_t fs;
    uint32_t gs;
    uint32_t ldt;
    uint16_t trap;
    uint16_t iomap_base;
} __packed __aligned(4096);

typedef struct __tss32__ tss32_t;

struct __tss64__ {
    uint32_t res1;
    uint64_t rsp[3];
    uint64_t res2;
    uint64_t ist[7];
    uint64_t res3;
    uint16_t res4;
    uint16_t iomap_base;
} __packed __aligned(4096);

typedef struct __tss64__ tss64_t;

struct __tss64_entry__ {
    uint16_t limit_low;	
    uint16_t base_low;
    uint8_t  base_mid_1;
    uint8_t  access;
    uint8_t  flags;
    uint8_t  base_mid_2;
    uint32_t  base_high;
    uint32_t  zero;
} __packed __aligned(4096);

typedef struct __tss64_entry__ tss64_entry_t;
typedef struct __tss64_entry__ ldt64_entry_t;


void init_gdt32();
void __setup_gdt32__();
void init_gdt64();
void init_gdt64_with_tss();
void __setup_gdt64__();
void __set_gdt_gate__(gdt_entry_t *gdt, uint32_t limit, uint32_t base, 
                        uint8_t access, uint8_t flags);
void set_segment_regs();

void init_idt32();
void __setup_idt32__();
void __set_idt32_gate__(idt32_entry_t *id, uint16_t handler_cs, 
                        uint32_t handler_offset, uint8_t attr);
void init_idt64();
void __setup_idt64__();
void __set_idt64_gate__(idt64_entry_t *id, uint16_t handler_cs, 
                        uint64_t handler_offset, uint8_t attr);
void __load_tss__(uint16_t idx);
void __set_tss64_entry__(tss64_entry_t *te, uint32_t limit, uint64_t base,
                           uint8_t access, uint8_t flags);
void __setup_fast_calls__();

#endif //__DESCR_TBLS_H__

