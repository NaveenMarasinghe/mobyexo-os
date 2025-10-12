#include <bus.h>
#include <errno.h>

#define MAX_DRIVERS 255

extern device_t platform_dev;
static uint8_t driver_count = 0;
driver_module_data_t *registered_drivers[MAX_DRIVERS];


int driver_load_func(const void *arg) {
    driver_module_data_t *driver_mod = (driver_module_data_t*)arg;
    printk("%s driver %s is loading from 0x%x\n", driver_mod->busname, driver_mod->driver->name, driver_mod->driver);
    registered_drivers[driver_count] = driver_mod;
    driver_count++;
    LIST_INIT(driver_mod->devclass->drivers);
    LIST_INSERT_HEAD(driver_mod->devclass->drivers, driver_mod->driver, driver_ent);
    return 0;
}

int startup_device_init() {
    int ret = 0;
    device_class_t *pdc = platform_dev.dev_class;
    if (!pdc) {
	ret = -ENODEV;
	goto out;
    }
    driver_list_t *pdc_drivers = pdc->drivers;
    driver_t *d = NULL;
    LIST_FOREACH(d, pdc_drivers, driver_ent) {
	if (d->ops.identify(platform_dev) < 0) {
	    ret = -ENODEV;
	    goto out;
	}
	if (d->ops.probe(platform_dev) < 0) {
	    ret = -ENODEV;
	    goto out;
	}
	if (d->ops.attach(platform_dev) < 0) {
	    ret = -ENODEV;
	    goto out;
	}
    }
out:
    return ret;
}

int scan_bus(driver_t *driver, device_t *dev) {
    driver = driver;
    dev = dev;
    return 0;
}
