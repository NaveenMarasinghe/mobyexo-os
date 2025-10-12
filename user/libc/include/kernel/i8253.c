#include <i8253.h>

__create_setup_i8253_func(0, 0x40)
__create_setup_i8253_func(1, 0x41)
__create_setup_i8253_func(2, 0x42)

int setup_i8253(uint8_t channel, uint8_t opmode, 
        uint8_t access_mode, uint32_t freq) {
    //Smallest frequency of PIT could handle
    //is 18Hz and the largest is 1193181Hz.
    //Any frequency request outside this range
    //will result in an error.
    if (freq < 18)
        return -1;
    if (freq > 1193181)
        return -1;
    uint32_t rem = 1193181%freq;
    uint16_t pit_reload_val = 1193181/freq;
    uint8_t cmd = channel | opmode | access_mode | (BCD_MODE ^ BCD_MODE);
    if (rem > (1193181/2)) {
        pit_reload_val++;
    }
    switch (channel) {
        case PIT_CHAN_0:
            __setup_i8253_0(cmd, pit_reload_val);
            break;
        case PIT_CHAN_1:
            __setup_i8253_1(cmd, pit_reload_val);
            break;
        case PIT_CHAN_2:
            __setup_i8253_2(cmd, pit_reload_val);
            break;
        default:
            __setup_i8253_0(cmd, pit_reload_val);
            break;
    }
    return 0;
}

int read_cnt_reg() {
    uint8_t count = 0;
    __asm__ __volatile__(
            "pushfq\n"
            "cli\n"
            "mov $0, %%al\n"
            "out %%al, $0x43\n"
            "in $0x40, %%al\n"
            "mov %%al, %%ah\n"
            "in $0x40, %%al\n"
            "rol $8, %%ax\n"
            "popfq\n"
            "sti"
            :"=a"(count)
            :
            :
            );
    return count;
}
