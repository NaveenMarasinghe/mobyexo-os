#ifndef __MODULE_H__
#define __MODULE_H__

#include <kinit.h>
//#define ADD_MODULE_DATA(name, group, data)

struct __module_data__;
typedef struct __module_data__ module_data_t;

typedef int (*module_handler_t)(const void*);

struct __module_data__ {
    const char* name;		//Name of the module
    const void* data;		//Data that will be passed into handler function
    module_handler_t handler; 	//Point this to a high level function that knows module internals
};

/*
 * kinit linker tag refers to a module_data_t struct which in-turn
 * will point to this function to initialize the module.
 */
int module_init(const void *data);

int startup_module_init();

#define ADD_MODULE(name, group, order, data)			\
	ADD_KINIT_OBJ(name, group, order, module_init, data);

#endif //__MODULE_H__

