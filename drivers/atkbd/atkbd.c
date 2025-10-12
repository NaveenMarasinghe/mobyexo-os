DATA_#include <atkbd.h>
#include <malloc.h>
#include <printk.h>

//atkbddev bss_dev;
//atkbdcmd bss_buffer[BUFFER_SIZE + 1];

void __init_atkbddev__(atkbddev *dev, uint8_t scan_code) {
	if (!dev)
		return;
	atkbdcmd init_seq[] = {ATKBD_STOP_SCAN, ATKBD_ACCESS_SCANCODE(scan_code), ATKBD_START_SCAN,
				ATKBD_ACCESS_SCANCODE(SCANCODE)};
	atkbddev_write((void*)dev, (void*)init_seq, sizeof(atkbdcmd) * 4);
}

int atkbddev_open(cdev* dev) {
    return 0;
}

int atkbddev_write(cdev *dev, void* buffer, size_t len) {
    return 0;
}

int atkbddev_read(cdev *dev, void *buffer, size_t len) {
    return 0;
}

int atkbddev_int_handler(void *dev, uint32_t status) {
    return 0;
}

