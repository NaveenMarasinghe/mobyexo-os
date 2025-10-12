#include <early_uart.h>
#include <printk.h>

serial_port_set_t sps;
uint16_t *com_addrs = (uint16_t*)BDA_COMM_INFO_ADDR; 

void early_uart_init() {
    sps.ports_detected = 0;
    sps.ports_used = 0;
    for(int i=0; i < 4; i++) {
	if (com_addrs[i] != 0) {
	    sps.ports_detected |= 1<<i;
	}
    }
    sps.init = 1;
}

int __early_uart_probe__(uint8_t port) {
    UART_INIT_COM(port, 9600);
    /*uint8_t rv = 0;
    early_uart_scratchpad_write(port, 0xBA);
    rv = early_uart_scratchpad_read(port);
    if (rv != 0xBA) //This is an old UART 8250
	return -1;*/
    return 0;
}


int early_uart_allocate_port(uint16_t baud) {
    if (sps.init != 1)
	return -1;
    for (int i=0; i<4; i++) {
	uint8_t pos = 1 << i;
	if ((sps.ports_detected & pos) && !(sps.ports_used & pos)) {
	    sps.ports_used |= pos; 
	    UART_INIT_COM(com_addrs[i], baud);
	    return com_addrs[i];
	}
    }
    return -1;
}

int early_uart_allocate_port_by_id(uint8_t port_num, uint16_t baud) {
    if (sps.init != 1)
	return -1;
    uint8_t pos = 1 << port_num;
    if ((sps.ports_detected & pos) && !(sps.ports_used & pos)) {
	sps.ports_used |= pos; 
	UART_INIT_COM(com_addrs[port_num], baud);
	return com_addrs[port_num];
    }
    return -1;
}

void early_uart_release_port(int port) {
    for (int i=0; i<4; i++) {
	uint8_t pos = 1 << i;
	if (port == com_addrs[i]) {
	    sps.ports_used &= (~pos);
	}
    }
}

