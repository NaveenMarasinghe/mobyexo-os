#ifndef __POSIX_TIME_H__
#define __POSIX_TIME_H__

#include <types.h>
#include <posix/signal.h>

#define TIMER_ABSTIME 0x1

#define CLOCK_REALTIME  0x0 /*Realtime clock of the system CMOS RTC*/
#define CLOCK_MONOTONIC 0x1 /*Monotonically increasing clock. TSC if it's invariant.*/

#define MAX_TV_NSEC 999999999

typedef uint64_t time_t;
typedef uint16_t clockid_t;

struct timespec;
typedef struct timespec timespec_t;

struct timespec {
    time_t tv_sec;
    /*A nano second value between 0 and 999999999*/
    long   tv_nsec;
};

struct itimerspec;
typedef struct itimerspec itimerspec_t;

struct itimerspec {
    struct timespec it_interval; //timer period
    struct timespec it_value;    //timer expiration
};


/*
 * name: timer_create
 * description: creates a new interval time.
 * args:
 *      - clockid: clock source to measure this timer (ignored in dynamic tick timer mode)
 *      - sevp:  a sigevent structure that specifies how the caller should be notified when the timer expires.
 *      - timerid: a pointer that will be initialized to the id of the timer created.
 */
int timer_create(clockid_t clockid, struct sigevent *sevp, timer_t *timerid);

/*
 * description: arm and fetch state of POSIX per-process timer
 * args:
 *      - timerid:     ID of the timer
 *      - flags:       TIMER_ABSTIME - interpret values in itimerspec as absoulte time 
 *                     (not relative time)
 *      - new_value:   New expiration time of the timer
 *      - old_value:   If not NULL buffer is filled values corresponding to the state of the previous expiration time.
 */
int timer_settime(timer_t timerid, int flags,
                  const struct itimerspec *new_value,
                  struct itimerspec *old_value);

/*
 * name: timer_gettime
 * description: fetch state of POSIX per-process timer.
 * args:
 *      - timerid: ID of the timer
 *      - curr_value:  Filled with values corresponding to the state of the expiration time.
 */
int timer_gettime(timer_t timerid, struct itimerspec *curr_value);

#endif //__POSIX_TIME_H__


