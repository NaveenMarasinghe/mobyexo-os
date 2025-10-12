#include <cmos.h>
#include <mem.h>

uint8_t cmos_read_reg(uint8_t reg) {
    __cmos_reg_sel(reg);
    for(int i=0;i<100;i++);
    return __cmos_reg_read();
}

void cmos_write_reg(uint8_t reg, uint8_t val) {
    __cmos_reg_sel(reg);
    for(int i=0;i<100;i++);
    __cmos_reg_write(val);
}

uint8_t cmos_update_in_progress() {
    __cmos_reg_sel(RTC_STAT_REG_A);
    for(int i=0;i<100;i++);
    return __cmos_reg_read() & 0x80;
}

int get_rtc_datetime(rtc_datetime_t *rtc) {
    int err = 0;
    rtc_datetime_t lrtc; 
    if (!rtc) {
        err = -EINVAL;
        goto out;
    }
    memset(rtc, '\0', sizeof(rtc_datetime_t));
    __asm__ __volatile__ ("cli");
    do {
        lrtc.second   = rtc->second;
        lrtc.minute   = rtc->minute;
        lrtc.hour     = rtc->hour;
        lrtc.week_day = rtc->week_day;
        lrtc.day    = rtc->day;
        lrtc.month  = rtc->month;
        lrtc.year   = rtc->year;
        while(cmos_update_in_progress());
        //No updates at this point.
        rtc->second      = cmos_read_reg(RTC_SECS);
        rtc->minute      = cmos_read_reg(RTC_MINS);
        rtc->hour        = cmos_read_reg(RTC_HRS);
        rtc->week_day    = cmos_read_reg(RTC_WKDAY);
        rtc->day    = cmos_read_reg(RTC_D_OF_MNTH);
        rtc->month  = cmos_read_reg(RTC_MNTH);
        rtc->year   = cmos_read_reg(RTC_YEAR);
    } while(
        (lrtc.second   != rtc->second)   ||
        (lrtc.minute   != rtc->minute)   ||
        (lrtc.hour     != rtc->hour)     ||
        (lrtc.week_day != rtc->week_day) ||
        (lrtc.day    != rtc->day)        ||
        (lrtc.month  != rtc->month)      ||
        (lrtc.year   != rtc->year));
    __asm__ __volatile__ ("sti");
    //Convert from BCD
    uint8_t regb = cmos_read_reg(RTC_STAT_REG_B);
    if (!(regb & 0x04)) {
        rtc->second = (rtc->second & 0x0F) + ((rtc->second / 16) * 10);
        rtc->minute = (rtc->minute & 0x0F) + ((rtc->minute / 16) * 10);
        rtc->hour = ( (rtc->hour & 0x0F) + (((rtc->hour & 0x70) / 16) * 10) ) | (rtc->hour & 0x80);
        rtc->week_day = (rtc->week_day & 0x0F) + ((rtc->week_day / 16) * 10);
        rtc->day = (rtc->day & 0x0F) + ((rtc->day / 16) * 10);
        rtc->month = (rtc->month & 0x0F) + ((rtc->month / 16) * 10);
        //add 2000 because we aren't reading century.
        rtc->year = 2000 + ((rtc->year & 0x0F) + ((rtc->year / 16) * 10));     }
out:
    return err;
}

uint64_t get_rtc_time() {
    rtc_datetime_t rtc;
    if (get_rtc_datetime(&rtc)) {
        return 0;
    }
    /* 
     * Compute number of days from the civil calendar starting from 01/01/1970
     * http://howardhinnant.github.io/date_algorithms.html#days_from_civil
     * 
     * */
    int32_t y = rtc.year;
    int32_t m = rtc.month;
    int32_t d = rtc.day;
    y -= m <= 2;
    const int era = (y >= 0 ? y : y-399) / 400;
    const uint32_t yoe = (y - era * 400);                           // [0, 399]
    const uint32_t doy = (153*(m + (m > 2 ? -3 : 9)) + 2)/5 + d-1;  // [0, 365]
    const uint32_t doe = yoe * 365 + yoe/4 - yoe/100 + doy;         // [0, 146096]
    uint64_t days = era * 146097 + (doe) - 719468;
    return (60*60*24*days) + (60*60*rtc.hour) + (60*rtc.minute) + rtc.second;
}

