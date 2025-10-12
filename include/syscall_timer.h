#ifndef __SYSCALL_TIMER_H__
#define __SYSCALL_TIMER_H__

#include <types.h>

/*
 * Description: create a POSIX per-process timer
 * clkid:       the timer use to measure time
 * sevp:        The sevp argument points to a sigevent structure that specifies how
 *              the caller should be notified when the timer expires.
 * timerid:     ID of the new timer (cannot be NULL)
 * return:      return zero on success. non-zero on failures
 */
int syscall_timer_create(clockid_t clkid, struct sigevent *sevp, 
                         timer_t *timerid);
/*
 * Description: arm and fetch state of POSIX per-process timer
 * timerid:     ID of the timer
 * flags:       TIMER_ABSTIME - interpret values in itimerspec as absoulte time 
 *              (not relative time)
 * new_value:   New expiration time of the timer
 * old_value:   If not NULL buffer is filled values corresponding to the state of
 *              the previous expiration time.
 */
int syscall_timer_settime(timer_t timerid, int flags,
                          const struct itimerspec *new_value,
                          struct itimerspec *old_value);

/*
 * Description: fetch state of POSIX per-process timer
 * timerid:     ID of the timer
 * curr_value:  Filled with values corresponding to the state of
 *              the expiration time.
 */
int syscall_timer_gettime(timer_t timerid, struct itimerspec *curr_value);


#endif //__SYSCALL_TIMER_H__

