#include <timer.h>
#include <printk.h>
#include <task.h>
#include <interrupts.h>
#include <task_timer.h>
#include <signal.h>

extern task_t *user_task;
extern interrupt_context_t int_ctx;
extern clock_t clocks[];

int reset_timer(task_timer_t *ttmr, uint64_t jiffies);
int _user_timer_handler(ktimer_handler_t *t);

int _user_timer_handler(ktimer_handler_t *t) {
    int ret = 0;
    signal_deliver(SIGRTMIN, KEXIT_SYSEXIT);
    //signal_deliver(SIGRTMIN, KEXIT_IRET);
    return ret;
}

int syscall_timer_create(clockid_t clkid, struct sigevent *sevp, timer_t *timerid) {
    struct sigevent *sev = NULL; 
    task_timer_t *ttmr = NULL; 
    timespec_t ts;
    clock_t *clk = NULL; 
    int ret = 0;
    clk = &(clocks[clkid]);
    if (!clk) {
        ret = -EINVAL;
        goto err;
    }
    sev = (struct sigevent*)kmalloc(sizeof(struct sigevent));
    if (!sev) {
        ret = -ENOMEM;
        goto err;
    }
    if (!copy_from_user((void*)sev, (void*)sevp, sizeof(struct sigevent))) {
        ret = -ENOMEM;
        goto err;
    }
    ttmr = (task_timer_t*)kmalloc(sizeof(task_timer_t));
    if (!ttmr) {
        ret = -ENOMEM;
        goto err;
    }
    ttmr->clkid = clkid;
    ttmr->sev = sev;
    ttmr->_utmr_id = (user_task->utmr_count)++;
    ttmr->_ktmr_id = -1;
    ttmr->interval.tv_sec = 0;
    ttmr->interval.tv_nsec = 0;
    ttmr->exp_time.tv_sec = 0;
    ttmr->exp_time.tv_nsec = 0;
    ttmr->overrun = 0;
    ttmr->flags = 0;
    //mask timer interrupts, so that timer interrupt handler won't
    //concurrently meddle with utmrs hashmap
    mask_hw_timer();
    add_task_timer_user(ttmr->_utmr_id, ttmr, &(user_task->utmrs));
    if (!copy_to_user(timerid, &(ttmr->_utmr_id), sizeof(timer_t))) {
        delete_task_timer_user(ttmr->_utmr_id, &(user_task->utmrs));
        ret = -ENOMEM;
        goto err;
    }
    goto out;
err:
    if (sev) {
        kfree(sev);
        sev = NULL;
    }
    if (ttmr) {
        kfree(sev);
        sev = NULL;
    }
out:
    //umask timer interrupts before we leave.
    unmask_hw_timer();
    return ret;
}

int syscall_timer_settime(timer_t timerid, int flags,
                  const struct itimerspec *new_value,
                  struct itimerspec *old_value) {
    int ret = 0;
    task_timer_t *ttmr = NULL; 
    clock_t *clk = NULL; 
    timespec_t ts, now;
    itimerspec_t tmrs;
    itimerspec_t old_tmrs;
    int is_abstime = flags & TIMER_ABSTIME;
    time_t now_nsec = 0, next_nsec = 0, exp_nsec=0;
    uint64_t jiffies = 0;

    //read in new timer spec from user
    if (!copy_from_user((void*)&tmrs, (void*)new_value, sizeof(itimerspec_t))) {
        ret = -ENOMEM;
        goto err;
    }

    if (tmrs.it_value.tv_nsec > MAX_TV_NSEC) {
        ret = -EINVAL;
        goto err;
    }

    //mask hawdware clock before touching data task_timer_t
    mask_hw_timer();
    ttmr = get_task_timer_user(timerid, &(user_task->utmrs));
    if (!ttmr) {
        ret = -EINVAL;
        goto err;
    }
    clk = &(clocks[ttmr->clkid]);
    if (clk->get_time(clk, &now)) {
        ret = -EINVAL;
        goto err;
    }
    
    now_nsec = SEC2NSEC(now.tv_sec) + now.tv_nsec;                       //now in nsecs
    exp_nsec = SEC2NSEC(ttmr->exp_time.tv_sec) + ttmr->exp_time.tv_nsec; //current
    next_nsec = SEC2NSEC(tmrs.it_value.tv_sec) + tmrs.it_value.tv_nsec;  //requested 

    old_tmrs.it_value.tv_sec = 0;
    old_tmrs.it_value.tv_nsec = 0;
    if (ttmr->exp_time.tv_sec || ttmr->exp_time.tv_nsec) {
        old_tmrs.it_value.tv_sec = NSEC2SEC(exp_nsec - now_nsec);
        old_tmrs.it_value.tv_nsec = (exp_nsec - now_nsec) - SEC2NSEC(old_tmrs.it_value.tv_sec);
    }
    old_tmrs.it_interval = ttmr->interval;

    //if tmrs.it_value.tv_sec and tmrs.it_value.tv_nsec are 0 (next_nsec is zero).
    //disarm the timer.
    if (next_nsec == 0) {
        goto out;
    }

    uint64_t new_nsec = 0;
    uint64_t new_sec = 0;
    if (flags & TIMER_ABSTIME) {
        if ((now_nsec + JIFFIES2NSEC(1)) >= next_nsec) {
            //timer is already expired. return immediately.
            //disarm existing timer
            ttmr->exp_time.tv_sec = 0;
            ttmr->exp_time.tv_nsec = 0;
            ttmr->overrun = (now_nsec + JIFFIES2NSEC(1)) - next_nsec;
            ttmr->flags = flags;
            ttmr->interval.tv_nsec = 0;
            ttmr->interval.tv_sec = 0;
            goto out;
        }
        //set expiration time (relative time).
        new_sec = NSEC2SEC(next_nsec - now_nsec);
        new_nsec = ((next_nsec - now_nsec) - SEC2NSEC(ttmr->exp_time.tv_sec));
        jiffies = new_sec + new_nsec;
        if (reset_timer(ttmr, jiffies)) {
            ret = -EINVAL;
            goto err;
        }
        ttmr->exp_time.tv_sec = new_sec;
        ttmr->exp_time.tv_nsec = new_nsec;
        ttmr->overrun = 0;
        ttmr->flags = flags;
        ttmr->interval.tv_nsec = 0;
        ttmr->interval.tv_sec = 0;
    }
    else {
        //reject if requested timer needs to be expired in less than a jiffy
        if (next_nsec < JIFFIES2NSEC(1)) {
            ret = -EINVAL;
            goto err;
        }
        //set hw_timer
        new_sec = SEC2JIFFIES(tmrs.it_value.tv_sec);
        new_nsec = NSEC2JIFFIES(tmrs.it_value.tv_nsec);
        jiffies = new_sec + new_nsec;
        if (reset_timer(ttmr, jiffies)) {
            ret = -EINVAL;
            goto err;
        }
        ttmr->exp_time.tv_sec = tmrs.it_value.tv_sec;
        ttmr->exp_time.tv_nsec = tmrs.it_value.tv_nsec;
        ttmr->interval.tv_sec = tmrs.it_interval.tv_sec;
        ttmr->interval.tv_nsec = tmrs.it_interval.tv_nsec;
        ttmr->overrun = 0;
        ttmr->flags = flags;
    }
out:
    //if timer exists in kernel timer wheel delete it
    if (!copy_to_user((void*)old_value, (void*)(&old_tmrs), sizeof(itimerspec_t))) {
        ret = -ENOMEM;
    }
err:
    unmask_hw_timer();
    return ret;
}


int reset_timer(task_timer_t *ttmr, uint64_t jiffies) {
    int err = 0;
    //if timer exists in kernel timer wheel delete it
    if (ttmr->_ktmr_id != -1) {
        ktimer_delete(ttmr->_ktmr_id);
    }
    if (jiffies) {
        ttmr->_ktmr_id = ktimer_create(_user_timer_handler, jiffies, 0);
        if (ttmr->_ktmr_id < 0) {
            err = -1;
            goto out;
        }
    }
out:
    return err;
}


int syscall_timer_gettime(timer_t timerid, struct itimerspec *curr_value) {
    int ret = 0;
    timespec_t ts;
    clock_t *clk = NULL;
    itimerspec_t tmrspec;
    if (!curr_value) {
        ret = -EINVAL;
        goto out;
    }
    mask_hw_timer();
    task_timer_t *ttmr = get_task_timer_user(timerid, &(user_task->utmrs));
    if (!ttmr) {
        ret = -EINVAL;
        goto out;
    }

    clk = &(clocks[ttmr->clkid]);
    if (clk->get_time(clk, &ts)) {
        ret = -EINVAL;
        goto out;
    }

    ts.tv_sec = ttmr->exp_time.tv_sec - ts.tv_sec;
    ts.tv_nsec = ttmr->exp_time.tv_nsec - ts.tv_nsec;;
    tmrspec.it_interval = ttmr->interval;
    tmrspec.it_value = ts;

    if (!copy_to_user(curr_value, &tmrspec, sizeof(itimerspec_t))) {
        ret = -ENOMEM;
        goto out;
    }
out:
    unmask_hw_timer();
    return ret;
}


void free_task_timer(task_timer_t *tt) {
    if (tt) {
        if (tt->sev) kfree(tt->sev);
        kfree(tt);
        tt = NULL;
    }
}

