#include <apic_timer.h>
#include <mem.h>
#include <cpuid.h>
#include <clocks.h>
#include <interrupts.h>

extern apic_t apic_obj;

int _sys_timer_int_h(void *dev, uint32_t err, void *regs);
apic_timer_handler _th;


int apic_timer_init() {
    unregister_interrupt_handler(APIC_TIMER_ISR);
    register_interrupt_handler(APIC_TIMER_ISR, _sys_timer_int_h, 0, NULL);
    return 0;
}

int __apic_start_timer(struct timespec *ts, uint8_t type) {
    extern syshz_t syshz;
    apic_t *apic = &apic_obj;
    apic_reg_t reg;
    int err = 0;

    apic_timer_clear();
    uint64_t ms = SEC2MSEC(ts->tv_sec) + NSEC2MSEC(ts->tv_nsec);
    uint64_t hz_ms = HZ2MHZ(syshz.apic_timer_hz);
    uint64_t ticks = ms * hz_ms;

    if (ticks <= 0) {
        return -EINVAL;
    }

    reg.data[0] = APIC_TIMER_DIV_1;

    uint64_t div = 1ULL << ((64-__builtin_clzll(ticks)) - 1);
    uint64_t div_mask = 0xff;
    while ((div ^ div_mask) > div_mask) {
        div/=2;
    }
    uint64_t init_count = ticks/div;

    memset(&(reg.data), '\0', sizeof(reg));
    switch(div) {
        case 1:
            reg.data[0] = APIC_TIMER_DIV_1;
            break;
        case 2:
            reg.data[0] = APIC_TIMER_DIV_2;
            break;
        case 4:
            reg.data[0] = APIC_TIMER_DIV_4;
            break;
        case 8:
            reg.data[0] = APIC_TIMER_DIV_8;
            break;
        case 16:
            reg.data[0] = APIC_TIMER_DIV_16;
            break;
        case 32:
            reg.data[0] = APIC_TIMER_DIV_32;
            break;
        case 64:
            reg.data[0] = APIC_TIMER_DIV_64;
            break;
        case 128:
            reg.data[0] = APIC_TIMER_DIV_128;
            break;
        default:
            err = -1;
            goto out;
    }
    APIC_WRITE_REG(apic, APIC_TIMER_DIV_CFG_REG, reg);

    memset(&(reg.data), '\0', sizeof(reg));
    if (type == PERIODIC_TIMER) {
        reg.data[0] = APIC_TIMER_ISR | APIC_TIMER_PERIODIC;
    }
    else if (type == ONESHOT_TIMER) {
        reg.data[0] = APIC_TIMER_ISR | APIC_TIMER_ONESHOT;
    }
    else if (type == DEADLINE_TIMER) {
        printk("APIC_TIMER_DEADLINE is not implemented\n");
        err = -EINVAL;
        goto out;
    }
    else {
        err = -EINVAL;
        goto out;
    }

    APIC_WRITE_REG(apic, APIC_LVT_TIMER_REG, reg);

    memset(&(reg.data), '\0', sizeof(reg));
    reg.data[0] = ticks;
    APIC_WRITE_REG(apic, APIC_TIMER_INIT_REG, reg);
out:
    return err;
}

int apic_start_periodic_timer(struct timespec *ts, apic_timer_handler th) {
    _th = th;
    return __apic_start_timer(ts, PERIODIC_TIMER);
}

int apic_start_oneshot_timer(struct timespec *ts, apic_timer_handler th) {
    _th = th;
    return __apic_start_timer(ts, ONESHOT_TIMER);
}

void apic_timer_clear() {
    apic_t *apic = &apic_obj;
    apic_reg_t reg;
    memset(&(reg.data), '\0', sizeof(reg));
    reg.data[0] = 0;
    APIC_WRITE_REG(apic, APIC_TIMER_INIT_REG, reg);
}

void apic_timer_mask() {
    apic_reg_t *reg_ptr = NULL;
    apic_reg_t reg;
    apic_t *apic = &apic_obj;
    reg_ptr = APIC_READ_REG(apic, APIC_LVT_TIMER_REG);
    reg.data[0] = reg_ptr->data[0] | APIC_MASK_INT;
    APIC_WRITE_REG(apic, APIC_LVT_TIMER_REG, reg);
}

void apic_timer_unmask() {
    apic_reg_t *reg_ptr = NULL;
    apic_reg_t reg;
    apic_t *apic = &apic_obj;
    reg_ptr = APIC_READ_REG(apic, APIC_LVT_TIMER_REG);
    reg.data[0] = reg_ptr->data[0] & ~(APIC_MASK_INT);
    APIC_WRITE_REG(apic, APIC_LVT_TIMER_REG, reg);
}

int _sys_timer_int_h(void *dev, uint32_t err, void *regs) {
    extern clock_t clocks[];
    timespec_t ts;
    clock_t *clk = &(clocks[CLOCK_MONOTONIC]);
    clk->get_time(clk, &ts);
    set_eoi();
    _th();
    return 0;
}

