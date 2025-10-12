#include <task_timer.h>

//task_timers by timer_t hashmap (user timers to sigvent mapping)
DEFN_HASHMAP(timer_t, ptask_timer_t, utimer_map)
//task_timers by timer_t hashmap (kernel timers to sigvent mapping)
DEFN_HASHMAP(ktimerid_t, ptask_timer_t, ktimer_map)

void init_task_timer_maps(utimer_map *_u, ktimer_map *_k) {
    init_hashmap_utimer_map(_u);
    init_hashmap_ktimer_map(_k);
}

//task_timers by timer_t map functions
void add_task_timer_user(timer_t id, task_timer_t *tmr, utimer_map *_u) {
    utimer_map_pair *p = (utimer_map_pair*)kmalloc(sizeof(utimer_map_pair));
    init_pair_utimer_map(p, id, tmr);
    put_hashmap_utimer_map(_u, p);
}

task_timer_t* get_task_timer_user(timer_t id, utimer_map *_u) {
    task_timer_t *t = NULL;
    get_hashmap_utimer_map(_u, id, &t);
    return t;
}

task_timer_t* delete_task_timer_user(timer_t id, utimer_map *_u) {
    utimer_map_pair *p = NULL;
    task_timer_t *t = NULL;
    remove_hashmap_utimer_map(_u, id, &p);
    if (p != NULL) {
        t = p->val;
        kfree(p);
    }
    return t;
}

//task_timers by ktimerid_t map functions
void add_task_timer_kernel(ktimerid_t id, task_timer_t *tmr, ktimer_map *_k) {
    ktimer_map_pair *p = (ktimer_map_pair*)kmalloc(sizeof(ktimer_map_pair));
    init_pair_ktimer_map(p, id, tmr);
    put_hashmap_ktimer_map(_k, p);
}

task_timer_t* get_task_timer_kernel(ktimerid_t id, ktimer_map *_k) {
    task_timer_t *t = NULL;
    get_hashmap_ktimer_map(_k, id, &t);
    return t;
}

task_timer_t* delete_task_timer_kernel(ktimerid_t id, ktimer_map *_k) {
    ktimer_map_pair *p = NULL;
    task_timer_t *t = NULL;
    remove_hashmap_ktimer_map(_k, id, &p);
    if (p != NULL) {
        t = p->val;
        kfree(p);
    }
    return t;
}

