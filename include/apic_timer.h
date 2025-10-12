#ifndef __APIC_TIMER_H__
#define __APIC_TIMER_H__

#include <apic.h>
#include <time.h>

#define PERIODIC_TIMER  0x0
#define ONESHOT_TIMER   0x1
#define DEADLINE_TIMER  0x2

#define APIC_TIMER_ISR 0x20

typedef void (*apic_timer_handler)(void);

int apic_timer_init();

int __apic_start_timer(struct timespec *ts, uint8_t type);
int apic_start_periodic_timer(struct timespec *ts, apic_timer_handler th);
int apic_start_oneshot_timer(struct timespec *ts, apic_timer_handler th);
void apic_timer_clear();
void apic_timer_mask();
void apic_timer_unmask();

#endif //__APIC_TIMER_H__

