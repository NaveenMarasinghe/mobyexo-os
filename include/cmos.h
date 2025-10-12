#ifndef __CMOS_H__
#define __CMOS_H__

#include <util.h>

#define CMOS_NMI_DISABLE  0x80

#define RTC_SECS       0x00
#define RTC_MINS       0x02
#define RTC_HRS        0x04
#define RTC_WKDAY      0x06
#define RTC_D_OF_MNTH  0x07
#define RTC_MNTH       0x08
#define RTC_YEAR       0x09
#define RTC_CENTURY    0x32
#define RTC_STAT_REG_A 0x0a
#define RTC_STAT_REG_B 0x0b

struct __rtc_datetime__;
typedef struct __rtc_datetime__ rtc_datetime_t;

struct __rtc_datetime__ {
    uint8_t second;
    uint8_t minute;
    uint8_t hour;
    uint8_t day;
    uint8_t week_day;
    uint8_t month;
    uint16_t year;
    uint8_t century;
    uint8_t registerB;
};

#define __cmos_reg_sel(reg)\
    outb(CMOS_NMI_DISABLE | reg, 0x70)

#define __cmos_reg_read()\
    inb(0x71)

#define __cmos_reg_write(val)\
    outb(val, 0x71)

void cmos_write_reg(uint8_t reg, uint8_t val);
uint8_t cmos_read_reg(uint8_t reg);
int get_rtc_datetime(rtc_datetime_t *rtc);
uint64_t get_rtc_time();

#endif //__CMOS_H__

