#ifndef __TIMER_H__
#define __TIMER_H__

#ifdef __POSIX_OS_TIMERS__
#include "posix_os_timer.h"
#endif //__POSIX_OS_TIMERS

#include <list.h>
#include <queue.h>
#include <errno.h>
#include <types.h>
#include <malloc.h>
#include <time.h>
#include <clocks.h>

#define WHEEL_MASK 0xfffffffffffff000
#define L1_MASK    0x0000000000000c00
#define L2_MASK    0x00000000000003ff
#define NR_L1_BUCKETS 4
#define NR_L2_BUCKETS 5
#define L2_BUCKET_BITS 2

#define TEXIST  1
#define TADDED  0

typedef unsigned long long int ktime_t;
typedef int64_t ktimerid_t;

struct __ktimer_handler__;
typedef int (*ktimer_handler_fn)(struct __ktimer_handler__ *th);

typedef struct __ktimer__ ktimer_t;
struct __ktimer__ {
    ktime_t tv;
#ifdef __KTIMER_PROFILE__
    ktime_t __exp_time_ns;
    ktime_t __hndl_time;
    ktime_t __timeout_proc_time;
#endif //__KTIMER_PROFILE__
    ktime_t exp_time;
    ktime_t create_time;
    uint8_t periodic;
    LIST_ENTRY(__ktimer__) ktimer_entry;
    LIST_HEAD(,__ktimer_handler__) handlers;
};

typedef struct __ktimer_handler__ ktimer_handler_t;
struct __ktimer_handler__ {
    ktimer_handler_fn handler;
    ktimerid_t id;
    ktimer_t *timer;
    LIST_ENTRY(__ktimer_handler__) handler_entry;
};

LIST_HEAD(__ktimer_head__, __ktimer__); 
typedef struct __l2_buckets__ l2_buckets_t;
struct __l2_buckets__ {
    LIST_HEAD_TYPE(__ktimer_head__) l1_bkts[NR_L1_BUCKETS];
};

struct __ktimer_wheel__ {
    l2_buckets_t l2_bkts[NR_L2_BUCKETS];
};

void ktimer_init(ktimer_t *tmr, ktimer_handler_t *handl, uint64_t tv, int periodic);
void ktimer_free(ktimer_t *tmr, uint8_t free_handlers);
int ktimer_wheel_init();

uint64_t get_tick_count();
int reset_hw_timer(ktimer_t *tmr);
void timeout();
int add_timer(ktimer_t *tmr);

ktimerid_t ktimer_create(ktimer_handler_fn, uint64_t t, uint8_t periodic);
void ktimer_delete(ktimerid_t id);

uint64_t _get_nsecs();

void mask_hw_timer();
void unmask_hw_timer();

struct differed_timer_node {
    ktimer_t *tmr;
    QUEUE_ENTRY(differed_timer_node);
};

#endif //__TIMER_H__

