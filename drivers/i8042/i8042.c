#include <i8042.h>
#include <printk.h>
#include <module.h>

#define RTIMEO 10
#define WTIMEO 10

int i8042_init() {
    int ret = 0;
    uint8_t port1 = 0, port2 = 0;
    uint8_t port1_dev = 0, port2_dev = 0;
    //Disable devices attached to port1 and port2.
    i8042_write_cmd(I8042_COMM_DISABLE_PORT1);
    i8042_write_cmd(I8042_COMM_DISABLE_PORT2);
    //Flush any data in PS2 port1 and port2 that we no longer care...
    i8042_read_data();
    //Make sure that status bit 0 set to 0 as we read from the port,
    //if not error out..
    if (i8042_read_ready(1)) {
	printk("i8042: Output Buffer is still full after initial reading!\n");
	ret = -ENOPROTOOPT;
	goto out;
    }
    //Get current configuration byte. Then change it to get what we want.
    i8042_write_cmd(I8042_COMM_READ);
    if (!i8042_read_ready(RTIMEO)){
	printk("i8042: Output Buffer is still empty. Port not ready for reading!\n");
	ret = -ENOPROTOOPT;
	goto out;
    }
    uint8_t i8042_confb = i8042_read_data();
    //do we have 2 ports?
    uint8_t is_dual_channel = i8042_confb & I8042_CONF_PORT2_CLK;
    //Disable interrupts on port1 and port2 and disable translation.
    i8042_confb &= !(I8042_CONF_PORT1_INTR);
    i8042_confb &= !(I8042_CONF_PORT2_INTR);
    i8042_confb &= !(I8042_CONF_PORT1_TRANS);
    //Write the new configuraion
    i8042_write_cmd(I8042_COMM_WRITE);
    if (!i8042_write_ready(WTIMEO)){
	printk("i8042: Input Buffer is full. Port not ready for writing!\n");
	ret = -ENOPROTOOPT;
	goto out;
    }
    i8042_write_data(i8042_confb);
    //Do self test
    if ((ret=i8042_self_test()))
	goto out;
    //Test channels
    if (!(ret=i8042_test_port(1)))
	port1 = 1;
    else
	goto out;
    if (is_dual_channel) {
	if (!(ret=i8042_test_port(12)))
	    port2 = 1;
	else
	    goto out;
    }
    //Enable ports that work
    if (port1) {
	i8042_write_cmd(I8042_COMM_ENABLE_PORT1);
	i8042_confb |= !(I8042_CONF_PORT1_INTR);
    }
    if (port2) {
	i8042_write_cmd(I8042_COMM_ENABLE_PORT2);
	i8042_confb |= !(I8042_CONF_PORT2_INTR);
    }
    //Enable interrupts on port1 and port2
    i8042_write_cmd(I8042_COMM_WRITE);
    if (!i8042_write_ready(WTIMEO)){
	printk("i8042 Input Buffer is full. Port not ready for writing!\n");
	ret = -ENOPROTOOPT;
	goto out;
    }
    i8042_write_data(i8042_confb);
    //Reset devices on port1 and port2
    if (port1 && i8042_reset_dev(1) == 0)
	port1_dev = 1;
    if (port2 && i8042_reset_dev(2) == 0)
	port2_dev = 1;
    //Detect device types in port1 and port2
    i8042_disable_dev(1);
    i8042_disable_dev(2);
    if (port1_dev) {
	int dev = i8042_detect_ps2_dev_type(1); 
	printk("PS2 Port1: 0x%x\n", dev);
    }
    if (port2_dev) {
	int dev = i8042_detect_ps2_dev_type(2); 
	printk("PS2 Port2: 0x%x\n", dev);
    }
    i8042_enable_dev(1);
    i8042_enable_dev(2);
out:
    return ret;
}

int i8042_self_test() {
    int ret = 0;
    i8042_write_cmd(I8042_COMM_TEST_PS2);
    if (!i8042_read_ready(RTIMEO)){
	printk("i8042: Output Buffer is still empty. Port not ready for reading!\n");
	ret = -ENOPROTOOPT;
	goto out;
    }
    uint8_t test = i8042_read_data();
    if (test == I8042_COMM_FAILED_PS2) {
	printk("i8042: Self test failed!\n");
	ret = -ENODEV;
	goto out;
    }
out:
    return ret;
}

int i8042_test_port(uint8_t port) {
    int ret = 0;
    uint8_t port_selector = 0;
    if (port == 1)
	port_selector = I8042_COMM_TEST_PORT1;
    else
	port_selector = I8042_COMM_TEST_PORT2;
    i8042_write_cmd(port_selector);
    if (!i8042_read_ready(RTIMEO)){
	printk("i8042: Output Buffer is still empty. Port not ready for reading!\n");
	ret = -ENOPROTOOPT;
	goto out;
    }
    uint8_t test = i8042_read_data();
    if (test == I8042_COMM_PASSED_PORT)
	goto out;
out:
    return ret;
}


int i8042_reset_dev(uint8_t port) {
    int ret = 0;
    if (port == 2)
	i8042_select_port2();
    if (!i8042_write_ready(WTIMEO)){
	printk("i8042 Input Buffer is full. Port not ready for writing!\n");
	ret = -ENOPROTOOPT;
	goto out;
    }
    i8042_write_data(0xFF);
    if (!i8042_read_ready(RTIMEO)){
	printk("i8042: Output Buffer is still empty. Port not ready for reading!\n");
	ret = -ENOPROTOOPT;
	goto out;
    }
    if (i8042_read_data() == 0xFA) {
	if (!i8042_read_ready(RTIMEO)){
	    printk("i8042: Output Buffer is still empty. Port not ready for reading!\n");
	    ret = -ENOPROTOOPT;
	    goto out;
	}
	if (i8042_read_data() == 0xAA) {
	    goto out;
	}
    }
out:
    return ret;
}

int i8042_read_ready(uint64_t t) {
    while (t-- > 0) {
	if (i8042_read_status() & I8042_STAT_OUT_BUFFER_FULL)
	    return 1;
	delay(1);
    }
    return 0;
}

int i8042_write_ready(uint64_t t) {
    while (t-- > 0) {
	if (!(i8042_read_status() & I8042_STAT_IN_BUFFER_FULL))
	    return 1;
	delay(1);
    }
    return 0;
}

int i8042_detect_ps2_dev_type(uint8_t port) {
    //Identify device
    if (port == 2) 
	i8042_select_port2();
    if (!i8042_write_ready(WTIMEO)) {
	printk("4\n");
	return -1;
    }
    i8042_write_data(0xF2);
    if (!i8042_read_ready(RTIMEO)) {
	printk("5\n");
	return -1;
    }
    uint8_t stat = i8042_read_data(); 
    if (stat != 0xFA) { 
	printk("6\n");
	return -1;
    }
    //Read 1 or 2 bytes of identification info from the device.
    int dev_identifier = 0;//i8042_read_data() << 8; 
    while (i8042_read_ready(RTIMEO)) {
	dev_identifier <<= 8;
        dev_identifier |= i8042_read_data();
    }
    return dev_identifier;
}

void i8042_select_port2() {
    i8042_write_cmd(I8042_COMM_WRITE_PORT2_IN_NXT_BYTE);
}

int i8042_disable_dev(uint8_t port) {
    //Disable scanning
    //Port 2 mangles 0xFA (ACK) with other commands when done on qemu.
    //Therefore we dissable twice and loop for two 0xFA (ACKs).
    int c = 0;
    int k = (port==2)?2:1;
    for (;c < k; c++) {
	if (port == 2) { 
	    i8042_select_port2();
	}
	if (!i8042_write_ready(WTIMEO)) {
	    printk("i8042: Port %i is not ready for writing!\n", port);
	    return -1;
	}
	i8042_write_data(0xF5);
    }
    uint32_t stat = 0; 
    while (i8042_read_ready(RTIMEO)) {
	stat <<= 8;
	stat |= i8042_read_data();
    }
    if (port == 2 && stat != 0xFAFA) { 
	printk("i8042: Port %i did not ACK! [0x%x]\n", port, stat);
	return -1;
    }
    if (port == 1 && stat != 0xFA00) { 
	printk("i8042: Port %i did not ACK! [0x%x]\n", port, stat);
	return -1;
    }
    return 0;
}

int i8042_enable_dev(uint8_t port) {
    //Enable scanning
    if (port == 2) { 
	i8042_select_port2();
    }
    if (!i8042_write_ready(WTIMEO)) {
	printk("i8042: Port %i is not ready for writing!\n", port);
	return -1;
    }
    i8042_write_data(0xF4);
    if (!i8042_read_ready(RTIMEO)) {
	printk("i8042: Port %i is not ready for reading!\n", port);
	return -1;
    }
    uint8_t stat = i8042_read_data(); 
    if (stat != 0xFA) {
	printk("i8042: Port %i did not ACK! [0x%x]\n", port, stat);
	return -1;
    }
    return 0;
}

static int i8042_probe(device_t dev) {
    dev = dev;
    return 0;
}

static int i8042_identify(device_t dev) {
    dev = dev;
    return 0;
}

static int i8042_attach(device_t dev) {
    dev = dev;
    return 0;
}

static int i8042_detach(device_t dev) {
    dev = dev;
    return 0;
}

static int i8042_shutdown(device_t dev) {
    dev = dev;
    return 0;
}

static int i8042_suspend(device_t dev) {
    dev = dev;
    return 0;
}

static int i8042_resume(device_t dev) {
    dev = dev;
    return 0;
}

device_class_t platform_i8042 = {
    "platform_i8042_class",
    NULL,
    NULL,
    NULL,
    0
};

static driver_t i8042_driver = {
   "i8042",
   { 
     i8042_probe, i8042_identify, i8042_attach,
     i8042_detach, i8042_shutdown, i8042_suspend,
     i8042_resume
   },
   sizeof(struct i8042_ref),
   NULL
};

ADD_DRIVER(i8042, platform, i8042_driver, &platform_i8042, 0, 0);


