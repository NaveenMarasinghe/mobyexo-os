#ifndef __TASK_TIMER_H__
#define __TASK_TIMER_H__

#include <types.h>
#include <hashmap.h>
#include <timer.h>
#include <memory/mem.h>

struct __task_timer__;
typedef struct __task_timer__ task_timer_t;
typedef task_timer_t* ptask_timer_t;

struct __task_timer__ {
    clockid_t clkid;
    struct sigevent *sev;
    timer_t _utmr_id;
    ktimerid_t _ktmr_id; 
    timespec_t interval;
    timespec_t exp_time;
    time_t overrun;
    uint32_t flags;
};

DECL_HASHMAP(utimer_map)
DECL_HASHMAP(ktimer_map)

void init_task_timer_maps(utimer_map *_u, ktimer_map *_k);

void add_task_timer_user(timer_t, task_timer_t*, utimer_map*);
task_timer_t* get_task_timer_user(timer_t, utimer_map*);
task_timer_t* delete_task_timer_user(timer_t, utimer_map*);

void add_task_timer_kernel(ktimerid_t, task_timer_t*, ktimer_map*);
task_timer_t* get_task_timer_kernel(ktimerid_t, ktimer_map*);
task_timer_t* delete_task_timer_kernel(ktimerid_t, ktimer_map*);

void free_task_timer(task_timer_t *tt);

#endif //__TASK_TIMER_H__

