#ifndef __CPU_H__
#define __CPU_H__

#include <x86_marc.h>
#include <cmos.h>
#include <time.h>

#define APIC_INTR_MODE 0x0
#define PIC_INTR_MODE  0x1

#define PIT_CLK_SRC  0x0
#define TSC_CLK_SRC  0x1

#define DEFN_MARC_TO_EXT_BUS_FREQ() \
    {133333000, /*MARC_UNKNOWN*/    \
     133333000, /*MARC_NEHALEM*/    \
     100000000, /*MARC_WESTMERE*/   \
     100000000, /*MARC_SANDYBIDGE*/ \
     100000000, /*MARC_IVYBRIDGE*/  \
     100000000, /*MARC_HASWELL*/    \
     100000000, /*MARC_BROADWELL*/  \
     24000000,  /*MARC_SKYLAKE*/    \
     24000000,  /*MARC_KABYLAKE*/    \
     100000000 } /*MARC_PHI*/     

struct __syshz__;
typedef struct __syshz__ syshz_t;

struct __syshz__ {
    int64_t cpu_hz;
    int64_t base_clock_hz;
    int64_t tsc_hz;
    int32_t tsc_multiplier;
    int64_t apic_timer_hz;
    uint8_t tsc_invariant;
};

#define NR_CLOCKS       2   /*Number of clocks*/
#define CLOCK_REALTIME  0x0 /*Realtime clock of the system CMOS RTC*/
#define CLOCK_MONOTONIC 0x1 /*Monotonically increasing clock. TSC if it's invariant.*/

struct __clock__;
typedef struct __clock__ clock_t;

typedef int (*__get_clock_time__)(clock_t *clk, timespec_t *ts);

struct __clock__ {
    uint8_t clock_id;
    uint64_t epoch;
    __get_clock_time__ get_time;
};

uint64_t rdtsc();

int64_t get_base_clk_hz(uint8_t clock_src, uint64_t marc);
int64_t get_cpu_hz(uint8_t clock_src, uint64_t marc);
int64_t get_tsc_hz(uint64_t marc);
int64_t get_apic_timer_hz(uint64_t marc);

int update_clock_hz(uint8_t clock_src);
int set_clocks();

#endif //__CPU_H__

