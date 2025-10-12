#ifndef __ATKBD_H__
#define __ATKBD_H__

#include <ring_buffer.h>
#include <interrupts.h>

typedef struct __atkbddev__ atkbddev;
typedef struct __atkbdcmd__ atkbdcmd;

#define WAIT_SCANCODE	0x1
#define WAIT_ACK 	0x2
#define NO_INIT 	0x4
#define INIT		0x5

#define ATKBD_IRQ_LINE	0x21

#define MAX_RETRY	0x3
#define BUFFER_SIZE 	256

#define SCANCODE   0x0
#define SCANCODE_1 0x1
#define SCANCODE_2 0x2
#define SCANCODE_3 0x3

#define ATKBD_ACCESS_SCANCODE_CMD	0xf0
#define ATKBD_ACCESS_SCANCODE(s)	{ATKBD_ACCESS_SCANCODE_CMD, s}
#define ATKBD_START_SCAN		{0xf4, 0}
#define ATKBD_STOP_SCAN			{0xf5, 0}

#define ATKBD_ACK 	0xfa
#define ATKBD_RESND 	0xfe
#define ATKBD_KEYERROR_1 	0xff
#define ATKBD_KEYERROR_2 	0xff
#define ATKBD_ST_PASSED		0xaa
#define ATKBD_ST_FAILED_1	0xfc
#define ATKBD_ST_FAILED_2	0xfd


#define ATKBD_DATA_PORT 0x60

struct __atkbdcmd__ {
	uint8_t cmd;
	uint8_t data; 
};

#ifdef __DRIVER__
DEFINE_RING_BUFFER(atkbdcmd);
#endif //__DRIVER__

/*
 * Device driver block.
 */
struct __atkbddev__ {
	#ifdef __DRIVER__
	ring_buffer(atkbdcmd) *atkbdcmdq;
	#endif //__DRIVER__
	int state;
	uint8_t retries;
	uint8_t scan_code;
	char keymap[];

	//char dev interface
	cdev_t kdbc;
	//device interface
	device_t dev;
};

/*
 * Initialize ATKBD device for a set of given parameters
 */
void __init_atkbddev__(atkbddev *dev, uint8_t scan_code);

/*
 * Create a new ATKBD device descriptor.
 */
int *atkbddev_open();

/*
 * Read/Write len number of bytes from/to device descriptor.
 */
int atkbddev_ioctl(cdev *dev, void *buffer, size_t len) __attribute__((optimize(0)));
int atkbddev_read(cdev *dev, void *buffer, size_t len);

/*
 * Interrupt handler
 */
int atkbddev_int_handler(void *dev, uint32_t status);

/********************************************************
 * Register this driver with device abstraction layer.
 * On interrupts process the ringbuffer and drive state.
 ********************************************************/

#endif //__ATKBD_H__

