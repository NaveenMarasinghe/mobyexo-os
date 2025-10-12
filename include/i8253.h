#ifndef __i8253_H__
#define __i8253_H__

#include <types.h>

#define INT_ON_TERM_CNT 0b0000
#define RATE_GEN        0b0100
#define HW_ONESHOT      0b1000
#define TERM_CNT        0b0000
#define SQRATE_GEN      0b0110

#define LATCH_CMD    0b00000000
#define LO_BYTE_ONLY 0b00010000
#define HI_BYTE_ONLY 0b00100000
#define HI_LO_BYTES  0b00110000

#define PIT_CHAN_0_PORT 0x40
#define PIT_CHAN_1_PORT 0x41
#define PIT_CHAN_2_PORT 0x42

#define PIT_CHAN_0 0b00000000
#define PIT_CHAN_1 0b01000000
#define PIT_CHAN_2 0b10000000

#define BCD_MODE 0b00000001

#define __create_setup_i8253_func(ID, PORT)\
void __setup_i8253_##ID (uint8_t cmd, uint16_t relo);\
void __setup_i8253_##ID (uint8_t cmd, uint16_t relo) {\
    __asm__ __volatile__(\
            "cli\n"\
            "pushfq\n"\
            "mov %%cl, %%al\n"\
            "out %%al, $0x43\n"\
            "mov %%bx, %%ax\n"\
            "out %%al, $" #PORT\
            "\n"\
            "mov %%ah, %%al\n"\
            "out %%al, $" #PORT\
            "\n"\
            "popfq\n"\
            "sti\n"\
            :\
            :"b"(relo), "c"(cmd)\
            :\
            );\
}

int read_cnt_reg();

int setup_i8253(uint8_t channel, uint8_t opmode, 
                uint8_t access_mode, uint32_t freq);

#endif //__i8253_H__

