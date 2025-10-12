#ifndef __CDEV_H__
#define __CDEV_H__

struct __cdev__;
typedef struct __cdev__ cdev_t;

struct __cdev_ops__;
typedef struct __cdev_ops__ cdev_ops_t;

struct __cdev__ {
    cdev_ops ops;
    char *dev_name;
    uint64_t dev_id;
};

struct __cdev_ops__ {
    (int)(*open)(cdev *dev);
    (int)(*close)(cdev *dev);
    (int)(*write)(cdev *dev, char *buffer, size_t len);
    (int)(*read)(cdev *dev, char *buffer, size_t len);
    (int)(*ioctl)(cdev *dev, uint64_t request, void *arg);
    (int)(*intr)(void *dev, uint32_t status);
};

#endif //__CDEV_H__

