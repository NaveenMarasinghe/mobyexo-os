#ifndef __USER_H__
#define __USER_H__

#include <task.h>
#include <memory/page.h>

//user space is identity mapped from 1GiB
#define USER_VM_START_ADDR 0x40000000
 
task_t* exec_user(void *img_addr);
task_t* exec_user2(void *img_addr);

void switch_to_user(task_t *tsk);

#endif //__USER_H__	
