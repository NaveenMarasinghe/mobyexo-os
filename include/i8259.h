#ifndef __I8259_H__
#define __I8259_H__

#include <types.h>
#include <util.h>

#define PIC_MASTER_CMD 0x20
#define PIC_MASTER_IMR 0x21
#define PIC_SLAVE_CMD  0xa0
#define PIC_SLAVE_IMR  0xa1
#define PIC_EOI        	0x20

#define PIC_ICW4_AUTO_EOI	0x02
#define PIC_MASTER_ICW4_DEFAULT 0x01
#define PIC_SLAVE_ICW4_DEFAULT  0x01
#define PIC_ICW1_INIT           0x10

#define PIC_RD_IS_REG	0x0a  //In service irqs
#define PIC_RD_IR_REG	0x0b  //Raised irqs

uint16_t __8259A_get_irq_register__(uint8_t ocw3);

void init_8259A(uint32_t master_offset, uint32_t slave_offset);
void shutdown_8259A();
void mask_8259A(uint8_t irq);
void mask_all_8259A();
void unmask_8259A(uint8_t irq);
void unmask_all_8259A();

uint16_t irq_service_8259A();
uint16_t irq_raised_8259A();

void eoi_8259A(uint8_t irq);

#endif //__I8259_H__

