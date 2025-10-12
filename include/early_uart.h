#ifndef __EARLY_UART_H__
#define __EARLY_UART_H__

#include <types.h>
#include <util.h>

#define BDA_COMM_INFO_ADDR 0x0400

#define COM1_BASE_ADDR 0x3F8
#define COM2_BASE_ADDR 0x2F8
#define COM3_BASE_ADDR 0x3E8
#define COM4_BASE_ADDR 0x3E8

#define UART_MAX_BAUDRATE 115200

#define UART_DISABLE_INTR(p)\
    outb(0x0, p+1)

#define UART_ENABLE_DLAB(p)\
    outb(0x80, p+1)

#define UART_SET_BAUDRATE(p, v)\
    outb(UART_MAX_BAUDRATE/v, p+0);\
    outb(0x0, p+1)

//8 bits, no parity and one stop bit
#define UART_SET_8B_NOPAR_ONESTPB(p)\
    outb(0x3, p+3)

//Enable fifo. clear with 14 byte threshold
#define UART_ENABLE_FIFO(p)\
    outb(0xc7, p+2)

//IRQ enabled and RTS/DSR set
#define UART_RTS_DSR(p)\
    outb(0x0b, p+4)

#define UART_INIT_COM(p, b)\
    UART_ENABLE_DLAB(p);\
    UART_SET_BAUDRATE(p, b);\
    UART_SET_8B_NOPAR_ONESTPB(p);\
    UART_ENABLE_FIFO(p);\
    UART_RTS_DSR(p)


#define early_uart_recvd(p)\
    (inb(p + 5) & 1)

#define early_uart_transmit_status(p)\
    (inb(port + 5) & 0x20)

struct __serial_port_set__;
typedef struct __serial_port_set__ serial_port_set_t;

struct __serial_dev__;
typedef struct __serail_dev__ serial_dev_t;

struct __serial_port_set__ {
    uint8_t ports_detected;
    uint8_t ports_used;
    uint8_t init;
};

int __early_uart_probe__(uint8_t port);

inline uint8_t early_uart_read(int port) {
    while (early_uart_recvd(port) == 0);
    return (uint8_t)inb((uint8_t)port);
}
 
inline void early_uart_write(int port, uint8_t b) {
    while (early_uart_transmit_status(port) == 0);
    outb(b, port);
}

inline uint8_t early_uart_scratchpad_read(int port) {
    while (early_uart_recvd(port) == 0);
    return (uint8_t)inb((uint8_t)port + 7);
}
 
inline void early_uart_scratchpad_write(int port, uint8_t b) {
    while (early_uart_transmit_status(port) == 0);
    outb(b, port + 7);
}

void early_uart_init();

int early_uart_allocate_port(uint16_t baud);

int early_uart_allocate_port_by_id(uint8_t port_num, uint16_t baud);

void early_uart_release_port(int port);


#endif //__EARLY_UART_H__

