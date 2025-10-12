#include <bus.h>
#include <list.h>
#include <printk.h>

static int root_probe(device_t dev) {
    dev = dev;
    return 0;
}

static int root_identify(device_t dev) {
    dev = dev;
    return 0;
}

static int root_attach(device_t dev) {
    dev = dev;
    return 0;
}

static int root_detach(device_t dev) {
    dev = dev;
    return 0;
}

static int root_shutdown(device_t dev) {
    dev = dev;
    return 0;
}

static int root_suspend(device_t dev) {
    dev = dev;
    return 0;
}

static int root_resume(device_t dev) {
    dev = dev;
    return 0;
}

driver_t root_driver = {
    "root",
    {
	root_probe,
	root_identify,
	root_attach,
	root_detach,
	root_shutdown,
	root_suspend,
	root_resume,
    },
    0,
    NULL
};

device_class_t platformdev_class = {
    "platform_class",
    NULL,
    NULL,
    NULL,
    0
};

device_list_t dev_list; 
device_t platform_dev = {
    "platform",
    "System Root Bus",
    "Mobydick",
    &dev_list,
    NULL,
    NULL,
    &platformdev_class,
    NULL
};

ADD_DRIVER_WITH_ORDER(root, platform, root_driver, &platformdev_class, 0, 0, KINIT_ORDER_FIRST);

