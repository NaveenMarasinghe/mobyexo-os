#ifndef __TASK_H__
#define __TASK_H__

#include <types.h>
#include <list.h>
#include <msr.h>
#include <memory/mem.h>
#include <memory/zone.h>
#include <memory/page.h>
#include <descr_tbls.h>
#include <regs.h>
#include <task_timer.h>

//Stack size in number of pages
#ifdef LONGMODE
#define STACK_SIZE   1 //One 2M page
#define SYSEXIT_STACK_SIZE 0x8000
#else
#define STACK_SIZE   4 //Four 4K pages
#define SYSEXIT_STACK_SIZE 0x1000
#endif //LONGMODE

#define EXEC_USER    0x0
#define EXEC_KERNEL  0x1

struct __task__;
typedef struct __task__ task_t;

struct __segment__;
typedef struct __segment__ segment_t;

struct __segment__ {
    addr_t segment_vaddr;
    off_t segment_offset;
    off_t align;
    size_t size;
    size_t pages;
    uint64_t flags;
    LIST_ENTRY(__segment__) seg_ent;
};

struct __task__ {
    size_t nr_segments;
    addr_t entry_addr;      //Program entry
    addr_t stack_top;       //top of stack
    addr_t stack_bot;       //stack bottom
    addr_t syscall_sysexit_stack;   //upper 64 bytes of task stack
    addr_t syscall_sysexit_addr;    //sysexit jump address
    addr_t signal_sysexit_stack;   //sysexit stack for signals
    addr_t signal_sysexit_addr;    //sysexit jump address for signals
    addr_t image_base_addr; //start address of the loaded image
    addr_t elf_base_addr;   //start address of the ELF image
    uint64_t cr3;           //CR3: pml4 address
    uint8_t pg_flags;       //paging flags PG_ID_MAPED, PG_MODE
    uint64_t utmr_count;    //user timer counter
    utimer_map utmrs;       //task_timer_t map by user timer id
    ktimer_map ktmrs;       //task_tiemr_t map by ktimer id
    uint32_t pending_signal; //pending signal
    LIST_HEAD(,__segment__) seg_list;   //segments list
};


void task_switch_and_exec(task_t *tsk, uint8_t flags);

inline void task_exec(task_t *tsk) {
    #if defined(__i386)
    __asm__ __volatile__ (
        "cli\n"
        "mov %1, %%esp\n"
        "mov %%esp, %%ebp\n"
        "jmp *%0\n"
        :
        :"r"(tsk->entry_addr), "r"(tsk->stack_top)
	: "%esp", "%ebp");
    #elif defined(__x86_64__)
    __asm__ __volatile__ (
        "cli\n"
        "movq %1, %%rsp\n"
        "movq %%rsp, %%rbp\n"
        "jmp *%0\n"
        :
        :"r"(tsk->entry_addr), "r"(tsk->stack_top)
	: "%rsp", "%rbp");
    #endif
}

int startup_task_allocator(const void *module_data);

task_t* task_new();

void task_free(task_t *t);

#ifdef STAGE_0
void task_copy_pages(task_t *task, void* image_base, void* bin_base) __section("._switch_long");
#else
void task_copy_pages(task_t *task, void* image_base, void* bin_base);
#endif //STAGE_0

inline  segment_t* segment_new() {
    extern zone_t *segment_z;
    return zone_alloc(segment_z, NULL, 0);
}

inline void segment_free(segment_t *s) {
    extern zone_t *segment_z;
    zone_free(segment_z, (void*)s, 0);
}

inline void task_add_segment(task_t *task_ptr, segment_t *seg_ptr) {
    LIST_INSERT_HEAD(&(task_ptr->seg_list), seg_ptr, seg_ent);
}

int task_load_image(task_t *task, void *bin, uint8_t flags);


#define ADD_TASK_MODULE(name)\
    module_data_t name##_module_data = {                     \
        "/sys/kernel/" #name,                                \
        NULL,                                                \
        startup_task_allocator                               \
    };                                                       \
    ADD_MODULE(name, KINIT_GROUP_KSERVICES, KINIT_ORDER_THIRD, &name##_module_data)
#endif //__TASK_H__

