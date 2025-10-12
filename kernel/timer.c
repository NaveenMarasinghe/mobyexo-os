#include <timer.h>
#include <apic_timer.h>
#include <apic.h>
#include <i8259.h>

uint8_t tmr_masked;
struct __ktimer_wheel__ wheel;
ktimerid_t next_ktid;
ktimer_t *current_timer;
int current_l1_idx;
int current_l2_idx;

QUEUE_ALLOC(differed_timer_node) diff_timers;

void run_handler(ktimer_t *tmr, void* expired[][2], size_t nr_expired, ktime_t timedout);

uint64_t _get_nsecs() {
    extern clock_t clocks[];
    timespec_t ts;
    clock_t *clk = &(clocks[CLOCK_MONOTONIC]);
    clk->get_time(clk, &ts);
    return SEC2NSEC(ts.tv_sec) + ts.tv_nsec;
}

//extern void log_timer(ktimer_t *tmr, char *prefix_str);

int ktimer_wheel_init() {
    int i,j;
    tmr_masked = 0;
    for (i=0; i<NR_L2_BUCKETS; i++) {
	for (j=0; j<NR_L1_BUCKETS; j++) {
	    LIST_INIT(&((wheel.l2_bkts[i]).l1_bkts[j]));
	}
    }
    QUEUE_INIT(&(diff_timers), differed_timer_node);
    return 0;
}

void ktimer_init(ktimer_t *tmr, ktimer_handler_t *handl, uint64_t tv, int periodic) {
    tmr->tv = tv;
    tmr->exp_time = 0;
    tmr->periodic = periodic;
    LIST_INIT(&(tmr->handlers));
    LIST_INSERT_TAIL(&(tmr->handlers), handl, handler_entry);
}

void ktimer_free(ktimer_t *tmr, uint8_t free_handlers) {
    ktimer_handler_t **free_list = NULL;
    ktimer_handler_t *tmr_hndl = NULL;
    int ktimer_handler_cnt = 0;
    if (!free_handlers) {
        //kfree(tmr);
        return;
    }
    //Count the number of handlers (list length is not stored in the head, so 
    //it has to be counted). Then add their addresses to an array and delete them.
    LIST_FOREACH(tmr_hndl, &(tmr->handlers), handler_entry) {
        ktimer_handler_cnt++;
    }
    free_list = (ktimer_handler_t**)kmalloc(sizeof(ktimer_handler_t*)*ktimer_handler_cnt);
    ktimer_handler_cnt = 0;
    tmr_hndl = NULL;
    LIST_FOREACH(tmr_hndl, &(tmr->handlers), handler_entry) {
        free_list[ktimer_handler_cnt] = tmr_hndl;
        ktimer_handler_cnt++;
    }
    for (int i=0; i<ktimer_handler_cnt; i++) {
        //kfree(free_list[i]);
    }
    //kfree(tmr);
}

uint64_t get_tick_count() {
    extern clock_t clocks[];
    timespec_t ts;
    clock_t *clk = &(clocks[CLOCK_MONOTONIC]);
    clk->get_time(clk, &ts);
    return (SEC2JIFFIES(ts.tv_sec) + NSEC2JIFFIES(ts.tv_nsec));
}

void timeout() {
    //Unwind stack to it's original position at the time of the interrupt. This is 
    //because we never return with iret when this timeout handler is called.
    //Called by the interrupt handler.
    apic_timer_clear();
    ktimer_t *tmr = NULL;
    ktimer_t *min_tmr = NULL; 
    ktimer_t *old_tmr = current_timer;
    uint64_t now = 0;

#ifdef __KTIMER_PROFILE__
    ktime_t timedout = _get_nsecs();
    current_timer->__hndl_time = _get_nsecs(); 
#endif //__KTIMER_PROFILE__

    LIST_REMOVE(&((wheel.l2_bkts[current_l2_idx]).l1_bkts[current_l1_idx]),
                 current_timer, ktimer_entry);
    current_timer = NULL;
    int new_l1 = -1;
    int new_l2 = -1;
    int found = 0;
    int l1 = current_l1_idx;
    int l2 = current_l2_idx;

    void* expired[256][2];
    int expired_count = 0;
    now = get_tick_count();

    //Bulk of the time is spent here processing the timer wheel.
    //Is this efficient enough?
    while (l1 < current_l1_idx + NR_L1_BUCKETS) {
        if (found)
            break;
        while (l2 < NR_L2_BUCKETS) {
            if (!LIST_EMPTY(&((wheel.l2_bkts[l2]).l1_bkts[l1%NR_L1_BUCKETS]))) {
                //This list may have expired timers, collect them all.
                //If all the timers in the list are expired move on to next bucket.
                //Run handlers for all the expired timers and remove them from the wheel before
                //updating current_timer and setting the HW timer.
                ktimer_t *tmr_expd = NULL;
                LIST_FOREACH(tmr_expd, &((wheel.l2_bkts[l2]).l1_bkts[l1%NR_L1_BUCKETS]), ktimer_entry) {
                    if ((int64_t)(tmr_expd->exp_time - now) <= 0) {
#ifdef __KTIMER_PROFILE__
                        tmr_expd->__hndl_time = _get_nsecs(); 
#endif //__KTIMER_PROFILE__
                        expired[expired_count][0] = (void*)tmr_expd;
                        expired[expired_count][1] = (void*)(&((wheel.l2_bkts[l2]).l1_bkts[l1%NR_L1_BUCKETS]));
                        expired_count++;
                    }
                    else {
                        new_l1 = l1%NR_L1_BUCKETS;
                        new_l2 = l2;
                        found = 1;
                        break;
                    }
                }
                if (found)
                    break;
            }
            l2++;
        }
        if (!found) {
            l2 = 0;
            l1++;
        }
    }
    if (!found) {
        goto handle_exit;
    }
    for (int i=0; i<expired_count; i++) {
        LIST_REMOVE((LIST_HEAD_TYPE(__ktimer_head__)*)expired[i][1], (ktimer_t*)expired[i][0], ktimer_entry);
    }
    //Find the next timer that can trigger HW timer
    if (new_l1 >= 0 && new_l2 >= 0) {
        min_tmr = LIST_FIRST(&((wheel.l2_bkts[new_l2]).l1_bkts[new_l1]));
        tmr = NULL;
        LIST_FOREACH(tmr, &((wheel.l2_bkts[new_l2]).l1_bkts[new_l1]), ktimer_entry) {
            if ((min_tmr->exp_time > tmr->exp_time)) {
                min_tmr = tmr;
            }
        }
    }
    current_l1_idx = new_l1;
    current_l2_idx = new_l2;
    if (min_tmr != NULL) {
        //printk("ONTIME  : exp=%i | now=%i [%p]\n", min_tmr->exp_time, now, min_tmr);
        min_tmr->exp_time -= now;
        reset_hw_timer(min_tmr);
    }
handle_exit:
#ifdef __KTIMER_PROFILE__
    old_tmr->__timeout_proc_time = _get_nsecs() - timedout;
#endif //__KTIMER_PROFILE__
    //Run the handler of the timer that recevied this interrupt
    run_handler(old_tmr, expired, expired_count, timedout);
    ktimer_free(old_tmr, 1);
    return;
}

void run_handler(ktimer_t *tmr, void* expired[][2], size_t nr_expired, ktime_t timedout) {
    ktimer_handler_t *tmr_hndl = NULL;
    //place handlers of all the expired timers in differed timer queue
    for (int i=0; i<nr_expired; i++) {
        printk("[%p]\n",expired[i][0]);
#ifdef __KTIMER_PROFILE__
        ((ktimer_t*)expired[i][0])->__timeout_proc_time = _get_nsecs() - timedout;
#endif //__KTIMER_PROFILE__
        struct differed_timer_node *dt = (struct differed_timer_node*)kmalloc(sizeof(struct differed_timer_node));
        dt->tmr = (ktimer_t*)expired[i][0];
        QUEUE_PUSH(&(diff_timers), dt, differed_timer_node);
    }
    LIST_FOREACH(tmr_hndl, &(tmr->handlers), handler_entry) {
        if (tmr_hndl->handler) {
            tmr_hndl->handler(tmr_hndl);
        }
    }
}

int __attribute__((optimize("O0")))  add_timer(ktimer_t *tmr) {
    //__asm__ __volatile__ ("cli");
    mask_hw_timer();
    ktimer_t *etmr = NULL;
    uint64_t now = get_tick_count();
    int ret = 0;
    if (tmr->tv <= 0) {
        ret = -EINVAL;
        goto out;
    }
    if ((tmr->tv & WHEEL_MASK) > 0) {
        //TODO: ADD TO BIG WHEEL
        ret = -EINVAL;
        goto out;
    }
    tmr->exp_time = (now + tmr->tv);

#ifdef __KTIMER_PROFILE__
    tmr->__exp_time_ns = _get_nsecs() + JIFFIES2NSEC(tmr->tv);
#endif //__KTIMER_PROFILE__

    //log_timer(tmr, "TIMER-ADD");
    int l1_pos = (L1_MASK & tmr->exp_time) >> L2_BUCKET_BITS * NR_L2_BUCKETS;
    int l2_pos = 0;
    if (L2_MASK & tmr->exp_time)
        l2_pos = (8*sizeof(ktime_t)) - __builtin_clzll(L2_MASK & tmr->exp_time) - 1; 
    l2_pos = l2_pos/L2_BUCKET_BITS;
    LIST_FIRST(&(tmr->handlers))->id = next_ktid;
    next_ktid++;
    //Find a timer that expires at the same time. If such timer does not exist insert this ktimer to
    //wheel, else insert this ktimer's handler in handlers list of the existing timer.
    LIST_FOREACH(etmr, &((wheel.l2_bkts[l2_pos]).l1_bkts[l1_pos]), ktimer_entry) {
        if (etmr->exp_time == tmr->exp_time) {
            //printk("FOUND AN EXISTING TIMER @ %p\n", etmr);
            LIST_FIRST(&(tmr->handlers))->timer = etmr;
            LIST_INSERT_TAIL(&(etmr->handlers), LIST_FIRST(&(tmr->handlers)), handler_entry);
            ret = TEXIST;
            goto out;
        }
    }
    LIST_INSERT_TAIL(&((wheel.l2_bkts[l2_pos]).l1_bkts[l1_pos]), tmr, ktimer_entry); 
    etmr=NULL;
    if ((current_timer == NULL) || ((current_timer != NULL) && (current_timer->exp_time > tmr->exp_time))) {
        reset_hw_timer(tmr);
        current_l1_idx = l1_pos;
        current_l2_idx = l2_pos;
    }
    LIST_FIRST(&(tmr->handlers))->timer = tmr;
    ret = TADDED;
out:
    //__asm__ __volatile__ ("sti");
    unmask_hw_timer();
    return ret;
}

int reset_hw_timer(ktimer_t *tmr) {
    int err = 0;
    if (current_timer != NULL) {
      apic_timer_clear();
        current_timer = NULL;
    }
    struct timespec ts;
    ts.tv_sec = JIFFIES2SEC(tmr->tv);
    ts.tv_nsec = JIFFIES2NSEC(tmr->tv - SEC2JIFFIES(ts.tv_sec));
    if ((err=apic_start_oneshot_timer(&ts, timeout))) {
        printk("failed to set timer\n");
        goto out;
    }
    current_timer = tmr;
out:
    //printk("<%i> | %i\n", ts.tv_nsec, err);
    return err;
}

ktimerid_t ktimer_create(ktimer_handler_fn h, uint64_t t, uint8_t periodic) {
    extern clock_t clocks[];
    timespec_t tsx;
    ktimer_t *tmr = (ktimer_t*)kmalloc(sizeof(ktimer_t));
    ktimer_handler_t *hndl = (ktimer_handler_t*)kmalloc(sizeof(ktimer_handler_t));
    hndl->handler = h;
    ktimer_init(tmr, hndl, t, periodic);
    int ret = add_timer(tmr);
    if (ret != TADDED) {
        ktimer_free(tmr, 0);
        ret = -1;
    }
    else {
        clock_t *clk = &(clocks[CLOCK_MONOTONIC]);
        clk->get_time(clk, &tsx);
        tmr->create_time = SEC2JIFFIES(tsx.tv_sec) + NSEC2JIFFIES(tsx.tv_nsec);
        ret = hndl->id;
    }
    /*if (ret == -EINVAL)
        return -1;
    return hndl->id;*/
    return ret;
}

void ktimer_delete(ktimerid_t id) {
    ktimer_t *etmr = NULL;
    ktimer_handler_t *th = NULL;
    int id_found = 0;
    int l1 = 0;
    int l2 = 0;
    //TODO: store id to it's bucket location mapping in a hash table to eliminate
    //two nested for loops below (that advances l1 and l2)
    for (l2=0; l2 < NR_L2_BUCKETS; l2++) {
        for (l1=0; l1 < NR_L1_BUCKETS; l1++) {
            LIST_FOREACH(etmr, &((wheel.l2_bkts[l2]).l1_bkts[l1]), ktimer_entry) {
                LIST_FOREACH(th, &(etmr->handlers), handler_entry) {
                    if (th->id == id) {
                        //log_timer(etmr, ">>> FOUND");
                        id_found = 1;
                        LIST_REMOVE(&(etmr->handlers), th, handler_entry);
                        //kfree(th);
                        th=NULL;
                        goto search_done;
                    }
                }
            }
        }
    }
search_done:
    if (id_found && LIST_EMPTY(&(etmr->handlers))){
        LIST_REMOVE(&((wheel.l2_bkts[l2]).l1_bkts[l1]),etmr, ktimer_entry);
        ktimer_free(etmr, 1);
    }
}

void mask_hw_timer() {
    //tmr_masked operations are NOT atomic.
    //tmr_masked is NOT a semaphore OR any kind of a synchronization construct.
    //mask_hw_timer is not reentrant either.
    //OBJECTIVE HERE IS TO PREVENT NESTED CALLS TO unmask_hw_timer UNMASKING HW TIMER
    //MASKED BY A PREVIOUS HIGHER LEVEL mask_hw_timer CALL IN THE CALL STACK.
    if (!tmr_masked) {
        apic_timer_mask();
        tmr_masked++;
    }
}

void unmask_hw_timer() {
    //tmr_masked operations are not atomic.
    //tmr_masked is not a semaphore or any kind of synchronization construct.
    //mask_hw_timer is not reentrant either.
    //OBJECTIVE HERE IS TO PREVENT NESTED CALLS TO unmask_hw_timer UNMASKING HW TIMER
    //MASKED BY A PREVIOUS HIGHER LEVEL mask_hw_timer CALL IN THE CALL STACK.
    if (tmr_masked == 1) { 
        apic_timer_unmask();
        tmr_masked--;
    }
}

