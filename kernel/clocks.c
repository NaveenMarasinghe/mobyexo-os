#include <msr.h>
#include <cpuid.h>
#include <apic.h>
#include <acpi.h>
#include <ioapic.h>
#include <mem.h>
#include <interrupts.h>
#include <i8253.h>
#include <printk.h>
#include <clocks.h>
#include <x86_marc.h>

extern cpuid_t cpuid_obj;
extern apic_t apic_obj;
extern ioapic_t ioapic_obj;

int tsc_hz_probe_inth(void *dev, uint32_t err, void *regs);
int64_t _get_tsc_hz_pit();
int apic_timer_hz_probe_inth(void *dev, uint32_t err, void *regs);
int64_t _get_apic_timer_hz_pit();
int64_t _get_base_clk_hz_pit();
int64_t _get_base_clk_marc(uint64_t marc);
uint8_t _is_variable_tsc();
uint8_t _is_const_tsc();
int32_t _get_max_non_turbo_ratio(uint64_t marc);
uint64_t marc2freq[] = DEFN_MARC_TO_EXT_BUS_FREQ();

int tsc2time(clock_t *clk, timespec_t *ts);
int rtc2time(clock_t *clk, timespec_t *ts);
int nulltime(clock_t *clk, timespec_t *ts);

//volatile, this is modified by interrupt handler and read by _get_cpu_hz.
volatile uint64_t ticks_s, ticks_e;
volatile int count;

#define PIT_SAMPLE_HZ  100

syshz_t syshz;
clock_t clocks[NR_CLOCKS];

int64_t get_cpu_hz(uint8_t clock_src, uint64_t marc) {
    return -1;
}

int update_clock_hz(uint8_t clock_src) {
    uint64_t marc = get_cpu_marc();
    if (!marc) {
        printk("Unknown microarchitecture!!!\n");
        return -1;
    }
    read_tsc_bclk_ratio(&cpuid_obj);
    read_core_frequency(&cpuid_obj);
    if (cpuid_obj.core_base_freq_mhz) {
        syshz.cpu_hz = cpuid_obj.core_base_freq_mhz * 1000000;
    }
    else
        syshz.cpu_hz = get_cpu_hz(clock_src, marc);
    if (cpuid_obj.bclk_hz)
        syshz.base_clock_hz = cpuid_obj.bclk_hz;
    else
        syshz.base_clock_hz = get_base_clk_hz(clock_src, marc);
    if (cpuid_obj.tsc_bclk_ratio)
        syshz.tsc_hz = syshz.base_clock_hz * cpuid_obj.tsc_bclk_ratio;
    else
        syshz.tsc_hz = get_tsc_hz(marc);
    syshz.apic_timer_hz = get_apic_timer_hz(marc);
    return 0;
}

/**
 * Get base clock rate (nominal core crystal frequency)
 */
int64_t get_base_clk_hz(uint8_t clock_src, uint64_t marc) {
    int64_t ext_freq = _get_base_clk_marc(marc);
    if (ext_freq > 0) {
        return ext_freq;
    }
    if (clock_src == PIT_CLK_SRC)
        return _get_base_clk_hz_pit();
    else
        return -1;
}

/**
 * Find base clock rate (nominal core crystal frequency) by micro architecture
 */
int64_t _get_base_clk_marc(uint64_t marc) {
    /*find family and model bits of the cpu from cpuid and find the external bus speed specific to those values based on Intel Software Developer Manual section 35.*/
    if (marc == MARC_UNKNOWN || marc > MARC_PHI || marc <= 0)
        return -1;
    return marc2freq[marc];
}

int32_t _get_max_non_turbo_ratio(uint64_t marc) {
    int32_t ratio = -1;
    if (marc == MARC_NEHALEM ||
        marc == MARC_WESTMERE ||
        marc == MARC_SANDYBRIDGE ||
        marc == MARC_IVYBRIDGE ||
        marc == MARC_HASWELL ||
        marc == MARC_BROADWELL ||
        marc == MARC_SKYLAKE ||
        marc == MARC_KABYLAKE ||
        marc == MARC_PHI) {
        ratio = (rdmsr(MSR_PLATFORM_INFO) & MAX_NON_TURBO_RATIO)  >> 8;
    }

    return ratio;
}

/**
 * Find base clock rate (nominal core crystal frequency) using PIT timer.
 * This is the only way to find it when values cannot be retrieved based on micro architecture or 
 * CPUID or MSRs.
 */
int64_t _get_base_clk_hz_pit() {
    return -1;
}



int64_t get_tsc_hz(uint64_t marc) {
    //does this CPU has tsc
    extern cpuid_t cpuid_obj;
    int64_t freq = -1;
    syshz.tsc_multiplier = _get_max_non_turbo_ratio(marc);
    if (syshz.tsc_multiplier < 0) {
        printk("TSC seems to be running at CPU clock rate!\n");
        goto ret;
    }

    if (!syshz.tsc_multiplier) {
        printk("BCLK multiplier value for TSC not found. Measuring with PIT\n");
        freq = _get_tsc_hz_pit();
    }
    else {
        freq = syshz.tsc_multiplier * syshz.base_clock_hz;
        syshz.tsc_invariant = 0;
    }

    if (INVAR_TSC_DETECTED(cpuid_obj)) {
        printk("TSC: invariant (cpuid)\n");
        syshz.tsc_invariant = 1;
    }
    else if (TSC_DETECTED(cpuid_obj)) {
        if (_is_const_tsc()) {
            printk("TSC: constant\n");
            syshz.tsc_invariant = 0;
        }
        else if (_is_variable_tsc()) {
            printk("TSC: variable\n");
            syshz.tsc_invariant = 0;
        }
        else {
            //Some VMMs do not set CPUID:0x80000007:[8]
            //If TSC is there and it's neither constant nor variable
            //then it must be an invariant.
            printk("TSC: invariant (vmm)\n");
            syshz.tsc_invariant = 1;
        }
    }
    else {
        goto ret;
    }
ret:
    return freq;
}

uint8_t _is_const_tsc() {
    extern cpuid_t cpuid_obj;
    uint32_t family =  (GET_CPU_FAMILY(cpuid_obj) << 16);
    uint32_t model = GET_CPU_MODEL(cpuid_obj);
    uint32_t marc_bits = family | model;
    if (marc_bits >= 0xf0003) return 1;
    if (marc_bits == 0x6000e) return 1;
    if (marc_bits == 0x6000f) return 1;
    if (marc_bits == 0x60017) return 1;
    if (marc_bits == 0x6001c) return 1;
    return 0;
}

uint8_t _is_variable_tsc() {
    extern cpuid_t cpuid_obj;
    uint32_t family =  (GET_CPU_FAMILY(cpuid_obj) << 16);
    uint32_t model = GET_CPU_MODEL(cpuid_obj);
    uint32_t marc_bits = family | model;
    if (marc_bits == 0x60009) return 1;
    if (marc_bits == 0x6000d) return 1;
    if (marc_bits <= 0xf0002 && marc_bits >= 0xf0000) return 1;
    return 0;
}

int64_t _get_tsc_hz_pit() {
    ticks_e = 0;
    ticks_s = 0;
    uint32_t _tsc[2]; 
    if (!TSC_DETECTED(cpuid_obj)) {
        return -1;
    }
    //setup PIT irq in IOAPIC redirection table
    io_redirtab_t pit_irq = 0x20 | IOAPIC_FIX_DEL | IOAPIC_PHY_DST | 
                    IOAPIC_HI_POLARITY | IOAPIC_EDGE_TRIG |
                    ((uint64_t)(apic_obj.id) << 56);
    IOAPIC_SET_REDIR_TAB(ioapic_obj, 2, pit_irq);
    int_disable();
    unregister_interrupt_handler(0x20);
    register_interrupt_handler(0x20, tsc_hz_probe_inth, 0, NULL);
    setup_i8253(PIT_CHAN_0, HW_ONESHOT, HI_LO_BYTES, PIT_SAMPLE_HZ);

    //No worries, count and ticks_x are marked as volatile.
    count=0;
    __asm__ __volatile__ (
            "rdtsc"
            :"=a"(_tsc[0]), "=d"(_tsc[1])
            :
            :
            );
    ticks_s = ((((uint64_t)_tsc[1]) << 32) | (uint64_t)_tsc[0]);
    int_enable();
    while (!count);
    
    pit_irq = 0x20 | IOAPIC_FIX_DEL | IOAPIC_PHY_DST | 
        IOAPIC_HI_POLARITY | IOAPIC_EDGE_TRIG | IOAPIC_MASK_IRQ |
        ((uint64_t)(apic_obj.id) << 56);
    IOAPIC_SET_REDIR_TAB(ioapic_obj, 2, pit_irq);
    unregister_interrupt_handler(0x20);
    return (ticks_e - ticks_s)*PIT_SAMPLE_HZ;
}

int tsc_hz_probe_inth(void *dev, uint32_t err, void *regs) {
    uint32_t _tsc[2]; 
    __asm__ __volatile__ (
            "rdtsc"
            :"=a"(_tsc[0]), "=d"(_tsc[1])
            :
            :
            );
    count++;
    ticks_e = ((((uint64_t)_tsc[1]) << 32) | (uint64_t)_tsc[0]);
    return 0;
}

int64_t get_apic_timer_hz(uint64_t marc) {
    //NOTE: There is no microarch/EFI firmware location to apic timer hz mapping table
    //TODO: Find if such table exists and implement it similar to bclk lookup table
    return _get_apic_timer_hz_pit();
}

int64_t _get_apic_timer_hz_pit() {
    //sleep for 1/100 seconds and count APIC timer counter to determine
    //APIC timer frequency

    extern apic_t apic_obj;
    extern ioapic_t ioapic_obj;

    apic_t *apic = &apic_obj;
    apic_reg_t reg;
    apic_reg_t *reg_ptr = NULL;
    ticks_s = 0;
    ticks_e = 0;
    uint8_t sys_timer_irqn = 0;
    uint64_t sys_timer_irq_trig = IOAPIC_EDGE_TRIG;
    //disable interrupts
    int_disable();
    //Get irq redirection for irq0 from acpi madt
    //MADT_INTR_SRC_OVERIDES_LIST(acpi_obj);
    madt_intr_overrides_t ovr;
    if (!MADT_get_record(sys_timer_irqn, &ovr)) {
        sys_timer_irqn = ovr.global_sys_intr;
        if (IS_LEVEL_TRIG(ovr.flags)) {
            sys_timer_irq_trig = IOAPIC_LEVEL_TRIG;
        }
    }

    //setup PIT irq in IOAPIC redirection table
    io_redirtab_t pit_irq = 0x20 | IOAPIC_FIX_DEL | IOAPIC_PHY_DST | 
        IOAPIC_HI_POLARITY |  sys_timer_irq_trig |
        ((uint64_t)(apic_obj.id) << 56);
    IOAPIC_SET_REDIR_TAB(ioapic_obj, sys_timer_irqn, pit_irq);

    unregister_interrupt_handler(0x20);
    register_interrupt_handler(0x20, apic_timer_hz_probe_inth, 0, NULL);

    //set APIC timer counter with interrupt masked
    //div=1, count=0xffffffff
    reg.data[0] = APIC_TIMER_DIV_1;
    APIC_WRITE_REG(apic, APIC_TIMER_DIV_CFG_REG, reg);

    memset(&(reg.data), '\0', sizeof(reg));
    reg.data[0] = 0x0 | APIC_TIMER_ONESHOT | APIC_MASK_INT;
    APIC_WRITE_REG(apic, APIC_LVT_TIMER_REG, reg);

    memset(&(reg.data), '\0', sizeof(reg));
    reg.data[0] = 0xffffffff;
    APIC_WRITE_REG(apic, APIC_TIMER_INIT_REG, reg);

    setup_i8253(PIT_CHAN_0, HW_ONESHOT, HI_LO_BYTES, PIT_SAMPLE_HZ);

    reg_ptr = APIC_READ_REG(apic, APIC_TIMER_CURR_REG);
    ticks_s = reg_ptr->data[0];

    count=0;
    //enable interrupts
    int_enable();

    //wait...
    while (!count);

    pit_irq = 0x20 | IOAPIC_FIX_DEL | IOAPIC_PHY_DST | 
        IOAPIC_HI_POLARITY | sys_timer_irq_trig | IOAPIC_MASK_IRQ |
        ((uint64_t)(apic_obj.id) << 56);
    IOAPIC_SET_REDIR_TAB(ioapic_obj, sys_timer_irqn, pit_irq);
    unregister_interrupt_handler(0x20);

    return (ticks_s - ticks_e)*PIT_SAMPLE_HZ;
}


int apic_timer_hz_probe_inth(void *dev, uint32_t err, void *regs) {
    extern apic_t apic_obj;
    extern ioapic_t ioapic_obj;
    apic_t *apic = &apic_obj;
    int ret = 0;

    apic_reg_t *reg = APIC_READ_REG(apic, APIC_TIMER_CURR_REG);
    if (count) {
        goto out;
    }
    //update new counter value
    ticks_e = reg->data[0];
    count++;
out:
    return ret;
}

uint64_t rdtsc() {
    uint32_t _tsc[2]; 
    __asm__ __volatile__ (
            "rdtsc"
            :"=a"(_tsc[0]), "=d"(_tsc[1])
            :
            :
            );
    return ((((uint64_t)_tsc[1]) << 32) | (uint64_t)_tsc[0]);
}

int tsc2time(clock_t *clk, timespec_t *ts) {
    int err = 0;
    ts->tv_sec = 0;
    ts->tv_nsec = 0;
    if (clk == NULL || ts == NULL) {
        err = -EINVAL;
        goto out;
    }
    uint64_t diff = (rdtsc() - clk->epoch);
    ts->tv_sec = diff/syshz.tsc_hz;
    uint64_t nhz = HZ2NHZ(syshz.tsc_hz);
    if (nhz > 0) {
        ts->tv_nsec = (diff%syshz.tsc_hz)/HZ2NHZ((syshz.tsc_hz));
    }
out:
    return err;
}

int rtc2time(clock_t *clk, timespec_t *ts) {
    int err = 0;
    if (clk == NULL || ts == NULL) {
        err = -EINVAL;
        goto out;
    }
    uint64_t rtc_secs = get_rtc_time();
    if (!rtc_secs) {
        err = -ENOSYS;
        goto out;
    }
    ts->tv_sec = rtc_secs;
    ts->tv_nsec = 0;;
out:
    return err;
}

int nulltime(clock_t *clk, timespec_t *ts) {
    ts->tv_sec = 0;
    ts->tv_nsec = 0;;
    return -ENOSYS;
}

int set_clocks() {
    //Setup CLOCK_MONOTONIC
    printk("Setup clocks...\n");
    clock_t *clk = NULL;
    clk = &clocks[CLOCK_MONOTONIC];
    clk->clock_id = CLOCK_MONOTONIC;
    clk->epoch = rdtsc(clk);
    if (syshz.tsc_invariant) {
        clk->get_time = tsc2time;
    }
    else {
        clk->get_time = nulltime;
    }
    //Setup CLOCK_REALTIME
    clk = &clocks[CLOCK_REALTIME];
    clk->clock_id = CLOCK_REALTIME;
    clk->epoch = 0;
    clk->get_time = rtc2time;
    return 0;
}

