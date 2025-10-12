#ifndef __PAGE_H__
#define __PAGE_H__

#include <types.h>
#include <util.h>
#include <switch_64.h>
#include <errno.h>
#include <cpuid.h>

#ifdef LONGMODE
#define PAGE_SIZE	 	0x200000
#else
#define PAGE_SIZE 		4096
#endif


/**
 * Macro's and typedef for Paging.
 * Only paging mode we support is IA-32e, which is available only in X86_64 CPUs.
 * In IA-32e mode we have 4 level page table when page size is 4K in both 32bit and 64 modes.
 * (currently we don not support large pages, 2MiB and 1GiB sized.).
 * Linear(virtual) address resolves to components in IA-32e page table as shown in this diagram.
 *
 * +-----------------------------------------------------------------------------------------------+
 * | PML4 (47-39) | Directory Ptr (38-30) | Directory (29-21) | Page Table (20-12) | Offset (11-0) |
 * +-----------------------------------------------------------------------------------------------+
 *
 */

#define PG_TABLE_NR_ENTRIES	512

#define ENTRY_PRESENT  0x1
#define ENTRY_RW       0x2
#define ENTRY_USER     0x4
#define HUGE_PAGE_PD   0x80

extern cpuid_t cpuid_obj;

#define LADDR_MASK	((1ULL<<48) - 1)
#define PML4_SHIFT	(0x1ffULL<<39)
#define PDPTR_SHIFT	(0x1ffULL<<30)
#define PD_SHIFT	(0x1ffULL<<21)

#define HUGE_PAGE_MASK  0x1fffff

#define PAGE_WRITE_THROUGH 0x8
#define PAGE_CACHE_DISABLE 0x10

#define PG_ID_MAPPED 0x20
#define PG_USER 0x4
#define PG_WRITE 0x2
#define PG_INSTRUCTION_FETCH 0x10

#define PURGATORY_PAGE_ADDR  0x0       /*addr 0x0 to load page addr of long mode kernel*/
#define USER_COPY_PAGE_ADDR  0x600000  /*2MiB page to map user pages to kernel virtual mem*/
#define IOAPIC_PAGE_ADDR     0x400000  /*2MiB starting at 0x400000*/
#define APIC_PAGE_ADDR       0x200000  /*2MiB startign at 0x200000*/

#define PHYADDR_MASK (((1ULL<<(GET_MAXPHYADDR(cpuid_obj)))-1)^((1ULL<<21)-1))

#define PML4_OFFSET(__vaddr__)\
	((uint16_t)((uint64_t)((__vaddr__ & LADDR_MASK) & PML4_SHIFT) >> 39))

#define PDPTR_OFFSET(__vaddr__)\
	((uint16_t)((uint64_t)((__vaddr__ & LADDR_MASK) & PDPTR_SHIFT) >> 30))

#define PD_OFFSET(__vaddr__)\
	((uint16_t)((uint64_t)((__vaddr__ & LADDR_MASK) & PD_SHIFT) >> 21))


struct __pml4_table__;
typedef struct __pml4_table__ pml4_table_t;

struct __pdptr_table__;
typedef struct __pdptr_table__ pdptr_table_t;

struct __pd_table__;
typedef struct __pd_table__ pd_table_t;

struct __pml4_table__ {
	uint64_t entries[PG_TABLE_NR_ENTRIES];
};

struct __pdptr_table__ {
	uint64_t entries[PG_TABLE_NR_ENTRIES];
};

struct __pd_table__ {
	uint64_t entries[PG_TABLE_NR_ENTRIES];
};

/*
 * Create page table strcuture. Page table only has a full (512 entry) pml4 table.
 * All other levels do not exist at this point. Those will be created an inserted 
 * into page table followed by page faults or when pages are identity mapped.
 */
pml4_table_t* create_page_table(uint8_t);
pdptr_table_t* create_pdptr_table(uint8_t mode);
pd_table_t* create_pd_table(uint8_t mode);

/*
 * Get physical address of this mapping
 */
inline addr_t get_phyaddr(pml4_table_t *pml4, addr_t vaddr) {
    pdptr_table_t *pdptr = (pdptr_table_t*)(addr_t)(pml4->entries[PML4_OFFSET(vaddr)] & ~(0xfff));
    pd_table_t *pd = (pd_table_t*)(addr_t)(pdptr->entries[PDPTR_OFFSET(vaddr)] & ~(0xfff));
    uint64_t pde = pd->entries[PD_OFFSET(vaddr)];
    return (pde & PHYADDR_MASK) | (vaddr & ((1ULL << 21) - 1));
}

/*
 * Map a physical page to the given virtual address.
 */
int map_page(pml4_table_t *pml4, uint64_t flags, addr_t vaddr, addr_t paddr);

inline int is_page_aligned(addr_t addr){
    return !(addr%PAGE_SIZE);
}

inline uint64_t get_cr3(pml4_table_t *pml4, uint8_t pg_write_through, 
                            uint8_t pg_cache_disable) {
    uint64_t cr3 = (addr_t)pml4;
    cr3 = (pg_write_through? (cr3 | PAGE_WRITE_THROUGH) : cr3);
    cr3 = (pg_cache_disable? (cr3 | PAGE_CACHE_DISABLE) : cr3);
    return cr3;
}

inline void load_cr3(uint64_t cr3) {
#if defined(__x86_64__)
    __asm__ __volatile__ (
        "movq  %%rax, %%cr3\n"
        :
        :"a"(cr3)
        :
    );
#else //__i386
    cr3 = cr3;
#endif //__x86_64__
}

inline addr_t read_cr3() {
    addr_t cr3;
#if defined(__x86_64__)
    __asm__ __volatile__ (
        "movq  %%cr3, %%rax\n"
        :"=a"(cr3)
        :
        :
    );
#else //__i386
    __asm__ __volatile__ (
        "mov  %%cr3, %%eax\n"
        :"=a"(cr3)
        :
        :
    );
#endif //__x86_64__
    return cr3;
}

inline void flush_tlb_page(addr_t addr)
{
   __asm__ __volatile__ (
       "invlpg (%0)"
       :
       :"r" (addr)
       : "memory"
   );
}

inline void flush_tlb()
{
    load_cr3((uint64_t)read_cr3());
}

/*
 * Identity map given address range 
 */
int id_map_range(pml4_table_t *pml4, addr_t start, size_t pages, uint8_t mode);

/*
 * Map physical range to a virtual range
 */
int map_range(pml4_table_t *pml4, addr_t vstart, addr_t pstart, size_t pages, 
                 uint8_t flags);
/*
 * Discard mapping between a virtual and physical page.
 */
int unmap_page(pml4_table_t *pml4, addr_t vaddr);

int page_fault_handler(void *dev, uint32_t code, void *regs);

size_t copy_from_user(void *dst, void* src, size_t size);
size_t copy_to_user(void *dst, void* src, size_t size);

#endif //__PAGE_H__

