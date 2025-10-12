#include <i8259.h>
#include <printk.h>
 
uint16_t __8259A_get_irq_register__(uint8_t ocw3) {
	uint16_t regs;
	//Send operation control word 3 (ocw3) to PIC CMD port
	//to get register values corresponding to ocw2 value.
	//We combine two 8 bit registers {master, slave} order.
	outb(ocw3, PIC_MASTER_CMD);
	outb(ocw3, PIC_SLAVE_CMD);
	//PICs should now allow use to read requested registers.
	regs = (inb(PIC_MASTER_CMD) << 8) | inb(PIC_SLAVE_CMD);
	return regs;
}

void init_8259A(uint32_t master_offset, uint32_t slave_offset) {
	uint8_t m,s;
	m = inb(PIC_MASTER_IMR);
	s = inb(PIC_SLAVE_IMR);
	
	//Init
	outb(PIC_ICW1_INIT + PIC_MASTER_ICW4_DEFAULT, PIC_MASTER_CMD);
	delay(2);
	outb(PIC_ICW1_INIT + PIC_SLAVE_ICW4_DEFAULT, PIC_SLAVE_CMD);
	delay(2);

	//Set offsets
	outb(master_offset, PIC_MASTER_IMR);
	delay(2);
	outb(slave_offset, PIC_SLAVE_IMR);
	delay(2);

	//Setup cascading
	outb(0x4, PIC_MASTER_IMR);
	delay(2);
	outb(0x2, PIC_SLAVE_IMR);
	delay(2);
	
	//ICW4, switch to 8086/88 mode. For us this is the
	//default mode because we don't support 8085/87.
	outb(PIC_MASTER_ICW4_DEFAULT, PIC_MASTER_IMR);
	delay(2);
	outb(PIC_SLAVE_ICW4_DEFAULT, PIC_SLAVE_IMR);
	delay(2);

	//ICW4, set PICs to auto EIO
	outb(PIC_ICW4_AUTO_EOI, PIC_MASTER_IMR);
	delay(2);
	outb(PIC_ICW4_AUTO_EOI, PIC_SLAVE_IMR);
	delay(2);

	//Put back previous masks
	outb(m, PIC_MASTER_IMR);
	outb(s, PIC_SLAVE_IMR);

        unmask_all_8259A();
}

void mask_all_8259A() {
        uint8_t irql = 0x0;
        for (; irql<0x10; irql++) {
            mask_8259A(irql);
        }
}

void unmask_all_8259A() {
        uint8_t irql = 0x0;
        for (; irql<0x10; irql++) {
            unmask_8259A(irql);
        }
}

void shutdown_8259A() {
	__asm__ __volatile__("mov $0xff, %%al\n"
			     "out %%al, %0\n"
			     "out %%al, %1"
			     :
			     :"i"(PIC_SLAVE_IMR), "i"(PIC_MASTER_IMR));
}

void mask_8259A(uint8_t irq) {
	uint16_t p;
	uint8_t v;
	//IRQ line 0x0-0x7 handled by master.
	//0x8 - 0xf handled by slave.
	if (irq < 0x8)
		p = PIC_MASTER_IMR;
	else {
		p = PIC_SLAVE_IMR;
		irq -= 0x8;
	} 
	//Set the bit.
	v = inb(p);
	v |= (1 << irq);
	outb(v, p);
}

void unmask_8259A(uint8_t irq) {
	uint16_t p;
	uint8_t v;
	//IRQ line 0x0-0x7 handled by master.
	//0x8 - 0xf handled by slave.
	if (irq < 0x8)
		p = PIC_MASTER_IMR;
	else {
		p = PIC_SLAVE_IMR;
		irq -= 0x8;
	} 
	//Uset the bit.
	v = inb(p);
	v &= ~(1 << irq);
	outb(v, p);
}

uint16_t irq_service_8259A() {
	return __8259A_get_irq_register__(PIC_RD_IS_REG);
}

uint16_t irq_raised_8259A() {
	return __8259A_get_irq_register__(PIC_RD_IR_REG);
}

void eoi_8259A(uint8_t irq) {
	if (irq >= 8)
		outb(PIC_EOI, PIC_SLAVE_CMD);
	outb(PIC_EOI, PIC_MASTER_CMD);
}

