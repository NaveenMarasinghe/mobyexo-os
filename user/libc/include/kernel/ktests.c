#include <ktests.h>
#include <time.h>
#include <apic_timer.h>
#include <clocks.h>
#include <timer.h>

#define TIMER_SAMPLES 100

void _test_apic_timer_handler();
int _ktimer_handler();
volatile uint64_t variations[255][4];
volatile ktimerid_t last_expired_id = -1; 

void _test_apic_timer_handler() {
    test_clocks();
    printk("test_timer handler invoked!!!\n");
}

int _ktimer_handler(ktimer_handler_t *t) {
    //only compute stats. do not console out here...
#if defined(__KTIMER_PROFILE__)
    extern volatile ktimerid_t last_expired_id;
    extern volatile uint64_t variations[255][4];
    uint64_t now = _get_nsecs();
    uint64_t err = 0;                           //timer error;
    uint64_t inth = now - t->timer->__hndl_time; //time spent in interrupt handler
    int sign = 0;
    last_expired_id = t->id;
    if (t->timer->__exp_time_ns > now) {
        err = t->timer->__exp_time_ns - now;
        //printk(": err= +%i ns, inth= %i ns\n", err, inth);
        sign = 1;
    }
    else {
        err = now - t->timer->__exp_time_ns;
        //printk(": err= -%i ns, inth= %i ns\n", err, inth);
        sign = 0;
    }
    variations[t->id][0] = inth;
    variations[t->id][1] = err;
    variations[t->id][2] = sign;
    variations[t->id][3] = t->timer->__timeout_proc_time;
#endif //__KTIEMR_PROFILE__
    return 0;
}

void test_apic_timer() {
    struct timespec ts;
    ts.tv_sec = 0;
    ts.tv_nsec = 100000000; //run at 100ms
    if (apic_start_periodic_timer(&ts, _test_apic_timer_handler)) {
        printk("failed to set timer\n");
    }
    /*if (apic_start_oneshot_timer(&ts, _test_apic_timer_handler)) {
        printk("failed to set timer\n");
    }*/
}

void test_ktimer() {
    extern volatile ktimerid_t last_expired_id;
    extern volatile uint64_t variations[255][4];
    ktimer_wheel_init();
    int jiffies = 1;
    int timer_id = 0;
    for (;jiffies<TIMER_SAMPLES+1; jiffies+=1) {
        timer_id = ktimer_create(_ktimer_handler, jiffies, 0);
    }
    while (last_expired_id < timer_id);
    for (int i=0; i<last_expired_id+1; i++) {
        if (variations[i][2]) {
            printk("err= +%i ns, inth= %i ns (%i ns)\n", variations[i][1], variations[i][2], variations[i][3]);
        }
        else {
            printk("err= -%i ns, inth= %i ns (%i ns)\n", variations[i][1], variations[i][2], variations[i][3]);
        }
    }
}

void test_clocks() {
    extern clock_t clocks[];
    timespec_t ts;
    clock_t *clk = &(clocks[CLOCK_MONOTONIC]);
    if (clk->get_time(clk, &ts)) {
        printk("CLOCK_MONOTONIC: Not Found\n");
    }
    else {
        printk("CLOCK_MONOTONIC: %i (s), %i (ns)\n", ts.tv_sec, ts.tv_nsec); 
    }
    clk = &(clocks[CLOCK_REALTIME]);
    if (clk->get_time(clk, &ts)) {
        printk("CLOCK_REALTIME: Not Found\n");
    }
    else {
        printk("CLOCK_REALTIME: %i (s), %i (ns)\n", ts.tv_sec, ts.tv_nsec); 
    }
}

