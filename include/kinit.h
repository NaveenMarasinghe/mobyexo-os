#ifndef __KINIT_H__
#define __KINIT_H__

#include <util.h>
#include <types.h>
#include <linker_tags.h>
#include <list.h>
#include <printk.h>

#define KINIT_NR_GROUPS		3
#define KINIT_GROUP_KSERVICES	0x0
#define KINIT_GROUP_BUS		0x1
#define KINIT_GROUP_USER	0x2

#define KINIT_ORDER_FIRST 	0x00
#define KINIT_ORDER_SECOND 	0x01
#define KINIT_ORDER_THIRD 	0x02
#define KINIT_ORDER_FOURTH 	0x03
#define KINIT_ORDER_FIFTH 	0x04
#define KINIT_ORDER_MID		0x20
#define KINIT_ORDER_ANY		0x21

typedef int (*kinit_function_t)(const void*);

struct __kinit__;
typedef struct __kinit__ kinit_t;

struct __kinit__ {
    uint32_t group;                     //KINIT group this belongs to
    uint32_t order;                     //Order within the group
    kinit_function_t func;              //Point to a function capable of loading/initializing a module
    void *data;                         //Reference to the module this symbol corresponds to
    LIST_ENTRY(__kinit__) kinit_ent;    //Initialize to NULL. Will be used at boot time to populate group lists
} __packed __aligned(4);

struct __kinit_list__;
typedef struct __kinit_list__ kinit_list_t;

struct __kinit_list__ {
    LIST_HEAD(,__kinit__) kinit_head;
};

struct __kinit_groups__;
typedef struct __kinit_groups__ kinit_groups_t;

struct __kinit_groups__ {
    kinit_list_t lists[KINIT_NR_GROUPS];
};

typedef kinit_t* kinitp_t;
DECL_TAG_BOUNDS(kinitp_t, kinit);

extern kinit_groups_t grps;

#define __DUMP_KINIT_OBJ__(obj)           \
    printk("grp : 0x%x | ", obj->group);   \
    printk("ord : 0x%x | ", obj->order);   \
    printk("func: 0x%x | ", obj->func);    \
    printk("data: 0x%x\n", obj->data)    

inline void kinit_sort(uint32_t group) {
    kinit_t *ki = NULL, *kj = NULL;
    kinit_list_t list = grps.lists[group];
    LIST_FOREACH(ki, &(list.kinit_head), kinit_ent) {
	kj = ki;
	LIST_FOREACH_START_AT(kj, kinit_ent) {
	    if (ki->order > kj->order) {
		//Swap functions
		kinit_function_t tmp_func = ki->func;
		ki->func = kj->func;
		kj->func = tmp_func;
		//Swap data
		void* tmp_data = ki->data;
		ki->data = kj->data;
		kj->data = tmp_data;
		//Swap order
	        ki->order ^= kj->order;
	        kj->order ^= ki->order;
	        ki->order ^= kj->order;
	    }
	}	
    }
    /*ki = NULL;
    LIST_FOREACH(ki, &(list.kinit_head), kinit_ent) {
        printk("ki: ");
        __DUMP_KINIT_OBJ__(ki);
    }*/
}

inline void kinit_start() {
    kinitp_t *ptr = NULL;
    uint32_t i = 0;
    for (; i < KINIT_NR_GROUPS; i++) {
	LIST_INIT(&(grps.lists[i].kinit_head));
    }
    FOREACH_SYM(kinit, ptr) {
	LIST_INSERT_HEAD(&((grps.lists[((kinit_t*)(*ptr))->group]).kinit_head), (kinit_t*)(*ptr), kinit_ent);
    }
}

inline int kinit_load_group(uint32_t group) {
    kinit_t *k = NULL;
    kinit_list_t list = grps.lists[group];
    LIST_FOREACH(k, &(list.kinit_head), kinit_ent) {
        printk("----- %p\n", k);
	if (k->func(k->data) < 0) {
	    printk("Failed loading module at 0x%x\n", k);
	    return -1;
	}
    }
    return 0;
}

#define ADD_KINIT_OBJ(name, group, order, func, data)	\
    kinit_t name##_kinit = {	                        \
	group,						\
	order,						\
	func,						\
	data,						\
	NULL						\
    };							\
ADD_SYM(kinit, name##_kinit);


#endif //__KINIT_H__

