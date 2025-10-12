#ifndef __INTERRUPTS_H__
#define __INTERRUPTS_H__

#include <types.h>
#include <i8259.h>
#include <regs.h>

/*	To be used by code generating scripts.
 *
 @BUILD ISR_TYPE 	_isr
 @BUILD ISR_TBL_NAME 	__isr_tbl__
 @BUILD ISR_TBL_LEN	255
 @BUILD ISR_TBL_C	gen_isr_tbl.c
 */

struct __interrupt_context__;
typedef struct __interrupt_context__ interrupt_context_t;

struct __interrupt_context__ {
#if defined(__i386)
    x86_regs_t regs;
    uint32_t cs;
    uint32_t ss;
    uint32_t cr3;
#else //__x86_64__
    x86_64_regs_t regs;
    uint64_t cs;
    uint64_t ss;
    uint64_t cr3;
#endif //__i386
};

/*Use ISR_TYPE as type, if changed bad things will happen.*/
typedef void (*_isr)(void);

#if defined(__i386)
void isr_handler(x86_regs_t regs, uint32_t isr_num, uint32_t err, uint32_t cs, uint32_t ss, uint32_t cr3);
#else
void isr_handler(x86_64_regs_t *regs, uint64_t isr_num, uint64_t err, uint64_t cs, uint64_t ss, uint64_t cr3);
#endif

#define NR_INTERRUPTS 255

typedef int (*interrupt_handler_t)(void *dev, uint32_t err, void *regs); 

/*Initialize interrupt vector*/
void init_interrupt_vector();

/*Register an interrupt handler*/
int register_interrupt_handler(uint32_t int_num, interrupt_handler_t inth, uint32_t irq, void *dev);

/*Unregiter an interrupt handler*/
int unregister_interrupt_handler(uint32_t int_num);

inline void int_enable() {
	__asm__ __volatile__ ("sti");
}	

inline void int_disable() {
	__asm__ __volatile__ ("cli");
}	

inline void enable_irq(uint8_t irq) {
	unmask_8259A(irq);
}

inline void disable_irq(uint8_t irq) {
	mask_8259A(irq);
}

void set_eoi();

#endif //__INTERRUPTS_H__

