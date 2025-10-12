#include <types.h>
#include <errno.h>
#include <util.h>
#include <bus.h>

#ifndef __I8042_H__
#define __I8042_H__

#define I8042_DATA_REG		0x60	//Data register
#define I8042_STAT_REG		0x64	//Status register
#define I8042_COMM_REG		0x64	//Command register

/*
 * I8042 Controller status register
 */
#define I8042_STAT_OUT_BUFFER_FULL 	0x1	//Read only if set.
#define I8042_STAT_IN_BUFFER_FULL	0x2	//Write only if clear.
#define I8042_STAT_SYS_FLAG		0x4	//POST failed if set
#define I8042_STAT_CMD_SELECTOR		0x8	//Set=command for controller, Clear=Command for device
#define I8042_STAT_BIT4_DEPRICATED	0x10	//Not used
#define I8042_STAT_BIT5			0x20	//TODO: Figure this out
#define I8042_STAT_TIMEOUT_ERR		0x40	//Set=timeout error, Clear=no timeout error
#define I8042_STAT_PARITY_ERR		0x80	//Set=parity error, Clear=no parity error


/*
 * I8042 Controller commands
 */
#define I8042_COMM_READ		0x20		//Read 0th byte from controller memory , response is controller config byte
#define I8042_COMM_READ_N(N)	0x1F & N	//Read Nth byte from controller memory
#define I8042_COMM_WRITE	0x60		//Write 0th byte to contorller memory
#define I8042_COMM_WRITE_N(N)	0x1F & N	//Write Nth byte to controller memory
#define I8042_COMM_DISABLE_PORT2	0xA7	//Disable 2nd ps2 port, if 2 ports ar ethere
#define I8042_COMM_ENABLE_PORT2	0xA8		//Enable 2nd ps2 port
#define I8042_COMM_TEST_PORT2	0xA9		//Test 2nd ps2 port
#define I8042_COMM_PASSED_PORT	0x00		//Test 2nd ps2 port
#define I8042_COMM_TEST_PS2		0xAA	//Test ps2 controller
#define I8042_COMM_PASSED_PS2		0x55	//Test ps2 controller
#define I8042_COMM_FAILED_PS2		0xFC	//Test ps2 controller
#define I8042_COMM_TEST_PORT1	0xAB		//Test ps2 port 1
#define I8042_COMM_DIAG_DUMP	0xAC		//Diagnostic dump
#define I8042_COMM_DISABLE_PORT1	0xAD	//Disable port 1 
#define I8042_COMM_ENABLE_PORT1		0xAE	//Enable port 1
#define I8042_COMM_READ_INPUT_PORT	0xC0	//Not used
#define I8042_COMM_CP_INBH2STAT		0xC1	//Copyt bits 0 to 3 of input port to status bits 4 to 7
#define I8042_COMM_CP_INTH2STAT		0xC2	//Copyt buts 4 to 7 of input port to status bits 4 to 7
#define I8042_COMM_CTRL_READ_OUT	0xD0	//Reade controller ouput port
#define I8042_COMM_WRITE_NXT_CTRL_BYTE	0xD1	//Write next byte to controller output port
#define I8042_COMM_WRITE_PORT1_OUT_NXT_BYTE	0xD2	//Write next byte to port1 output
#define I8042_COMM_WRITE_PORT2_OUT_NXT_BYTE	0xD3	//Write next byte to port2 output
#define I8042_COMM_WRITE_PORT2_IN_NXT_BYTE	0xD4	//Write next byte to port2 input
#define I8042_COMM_RESET			0xF0	//Reset line
#define I8042_COMM_PULSE_LINE(N)	0xF0 & N	//Pulse line N

/*
 * I8042 Controller configuration bit masks
 */
#define I8042_CONF_PORT1_INTR	0x1	//enabled=1, disable=0
#define I8042_CONF_PORT2_INTR	0x2	//enable=1, disable=0
#define I8042_CONF_SYS_FLAG	0x4	//System passed POST=1, POST failed=0
#define I8042_CONF_PORT1_CLK	0x10	//Port1 clock enable=0, disable=1
#define I8042_CONF_PORT2_CLK	0x20	//Port2 clock enable=0, disable=1
#define I8042_CONF_PORT1_TRANS	0x40	//Port1 translation enable=1, disable=0

/*
 * I8042 Controller output port bit masks
 */
#define I8042_CTRL_RESET	0x1	//Always set to 1. Setting 0 will reset the CPU in an infinite loop
#define I8042_CTRL_A20		0x2	//A20 gate output
#define I8042_CTRL_PORT2_CLK	0x4	//Second PS2 port clock
#define I8042_CTRL_PORT2_DAT	0x8	//Second PS2 port data
#define I8042_CTRL_PORT1_OUT_FULL	0x10	//Output buffer full with byte from first PS/2 port (IRQ1)
#define I8042_CTRL_PORT2_OUT_FULL	0x20	//Output buffer full with byte from second PS/2 port (IRQ12)
#define I8042_CTRL_PORT1_CLK	0x40	//First PS2 port clock
#define I8042_CTRL_PORT1_DAT	0x80	//First PS2 port data


struct i8042_ref {
    device_t *dev;
};

/*
 * Device operations
 *
static int i8042_probe(device_t dev);

static int i8042_identify(device_t dev);

static int i8042_attach(device_t dev);

static int i8042_detach(device_t dev);

static int i8042_shutdown(device_t dev);

static int i8042_suspend(device_t dev);

static int i8042_resume(device_t dev);
*/


/*
 * Detect I8042 chip and initialize it.
 * Return 0 if successful.
 */
int i8042_init();

int i8042_read_ready(uint64_t t);

int i8042_write_ready(uint64_t t);

int i8042_detect_ps2_dev_type(uint8_t port);

void i8042_select_port2();

int i8042_enable_dev(uint8_t port);

int i8042_disable_dev(uint8_t port);

int i8042_test_port(uint8_t port);

int i8042_reset_dev(uint8_t port);

int i8042_self_test();

inline void i8042_write_data(uint8_t val) {
    outb(val, I8042_DATA_REG);
}

inline uint8_t i8042_read_data() {
    return inb(I8042_DATA_REG);
}

inline void i8042_write_cmd(uint8_t val) {
    outb(val, I8042_COMM_REG);
}

inline uint8_t i8042_read_status() {
    return inb(I8042_STAT_REG);
}

#endif //__I8042_H__

