#ifndef RTC_H
#define RTC_H

#include <stdint.h>
#include <stdbool.h>

void rtc_init(void);
bool rtc_set_hms(uint8_t hh, uint8_t mm, uint8_t ss);
bool rtc_set_datetime(uint8_t yy, uint8_t mo, uint8_t dd, uint8_t hh, uint8_t mm, uint8_t ss);
void rtc_get_date(uint8_t *yy, uint8_t *mo, uint8_t *dd);
void rtc_get_hms(uint8_t *hh, uint8_t *mm, uint8_t *ss);

#endif
