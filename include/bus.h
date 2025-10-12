#ifndef __DEVICE_H__
#define __DEVICE_H__

#include <types.h>
#include <list.h>
#include <module.h>

struct __driver__;
typedef struct __driver__ driver_t;

struct __device__;
typedef struct __device__ device_t;

struct __device_ops__;
typedef struct __device_ops__ device_ops_t;

struct __device_class__;
typedef struct __device_class__ device_class_t;


typedef int (*device_probe)(device_t);              //Probe device in bus
typedef int (*device_identify)(device_t);           //Identify device explicitly (platform devices that don't anounce them selves like LPC/SuperIO devices)
typedef int (*device_attach)(device_t);             //Attach this driver to system (this is called if driver matches idenitified/probed device)
typedef int (*device_detach)(device_t);             //Detach previously attached driver
typedef int (*device_shutdown)(device_t);           //System is about to shutdown, release this device and buffers (whatever device needs at this point)
typedef int (*device_suspend)(device_t);            //Suspend this device
typedef int (*device_resume)(device_t);             //Resume previously suspended device

/*
 * Device driver operations.
 */
struct __device_ops__ {
    device_probe probe;
    device_identify identify;
    device_attach attach;
    device_detach detach;
    device_shutdown shutdown;
    device_suspend suspend;
    device_resume resume;
};

typedef LIST_HEAD(,__driver__) driver_list_t;

struct __driver__ {
    char *name;
    device_ops_t ops;
    size_t ref_size;
    LIST_ENTRY(__driver__) driver_ent;
};

typedef LIST_HEAD(,__device__) device_list_t;

struct __device__ {
    char *name;                         //Name of the deivce
    char *desc;                         //Human readable long name of the device
    char *vendor_id;                 //Vendor id of the device
    device_list_t *children;             //Child devices of this device
    device_t *parent;                   //Parent device bus/controller driver
    driver_t *driver;                   //Driver of this device
    device_class_t *dev_class;          //Device class of this device
    LIST_ENTRY(__device__) dev_ent;     //Device list entry
};

struct __device_class__ {
    char *name;
    device_class_t *parent;
    driver_list_t *drivers;
    device_t **device_units;
    uint32_t max_units;
};

int startup_device_init();

struct __driver_module_data__;
typedef struct __driver_module_data__ driver_module_data_t;

typedef int (*load_driver)(void*);

int driver_load_func(const void* data);

struct __driver_module_data__ {
    driver_t *driver;           //driver that module gets linked into
    const char* busname;        //Name of the bus
    device_class_t *devclass;   //Device class of this driver
    load_driver load;           //Point this to a function that will initialize the driver (if this is a loadable module driver)
    void* load_arg;             //Arguments to pass at driver load time.
};

#define ADD_DRIVER_WITH_ORDER(name, bus, driver, devclass, onload, arg, order)       \
    driver_module_data_t name##_##bus##_driver_mdat = {                              \
        &driver,                                                                     \
        #bus,                                                                        \
	devclass,                                                                    \
        onload,                                                                      \
        arg                                                                          \
    };                                                                               \
    module_data_t name##_##bus##_module_data = {                                     \
        "/sys/drivers/" #bus "/" #name,                                              \
        &name##_##bus##_driver_mdat,                                                 \
        driver_load_func                                                             \
    };                                                                               \
    ADD_MODULE(name, KINIT_GROUP_BUS, order, &name##_##bus##_module_data);

#define ADD_DRIVER(name, bus, driver, devclass, onload, arg)                         \
    ADD_DRIVER_WITH_ORDER(name, bus, driver, devclass, onload, arg, KINIT_ORDER_MID) 

#endif //__DEVICE_H__

