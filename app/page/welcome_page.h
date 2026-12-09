#ifndef __WELCOME_PAGE_H__
#define __WELCOME_PAGE_H__

#include "rtc.h"

void welcome_page_display(void);
void err_page_display(void);
void wifi_page_display(void);
void main_page_display(void);
void main_page_redraw_inner_temperature(float temperature);
void main_page_redraw_inner_humidity(float humidity);
void main_page_redraw_outdoor_temperature(float temperature);
void main_page_redraw_outdoor_weather(const int code);
void main_page_redraw_time(rtc_date_time_t *time);
void main_page_redraw_date(rtc_date_time_t *date);
void main_page_redraw_weekday(rtc_date_time_t *date);
void main_page_redraw(void);
#endif /* __WELCOME_PAGE_H__ */
