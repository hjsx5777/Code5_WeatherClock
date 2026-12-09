#include <stdio.h>
#include "st7789.h"
#include "rtc.h"
#include "welcome_page.h"

void welcome_page_display(void)
{
    st7789_fill(0, 0, 319, 239, 0x0000);
    st7789_show_image(0, 0, &img_nowloading);
}

void wifi_page_display(void)
{
    st7789_fill(0, 0, 319, 239, 0xFFFF);
    st7789_show_image(85, 12, &img_wifi);
    st7789_show_cn_string_32(112, 181, "连接中", 0x0000, 0xFFFF);
}

void err_page_display(void)
{
    st7789_fill(0, 0, 319, 239, 0x0000);
    st7789_show_image(0, 0, &img_errorpage);
}

void main_page_display(void)
{
    st7789_fill(0, 0, 319, 239, 0x0000);
    st7789_fill(10, 8, 310, 109, 0xFFFF);
    st7789_fill(10, 120, 155, 230, 0xFFFF);
    st7789_fill(165, 120, 310, 230, 0xFFFF);
    st7789_show_image(12, 10, &img_wifi_logo);
    st7789_show_image(107, 175, &img_wenduji);
    st7789_show_cn_string_32(15, 124, "室内环境", 0x0000, 0xFFFF);
    st7789_show_cn_string_32(170, 124, "榆林", 0x0000, 0xFFFF);
    st7789_show_string_32(62, 160, "C", 0x0000, 0xFFFF);
    st7789_show_string_32(62, 190, "%", 0x0000, 0xFFFF);
    st7789_show_string_32(212, 170, "C", 0x0000, 0xFFFF);
}

/* void main_page_redraw(void)
{
    main_page_redraw_time();
    main_page_redraw_date();
    main_page_redraw_weekday();
    main_page_redraw_inner_temperature(999);
    main_page_redraw_inner_humidity(999);
    main_page_redraw_outdoor_temperature(999);
    main_page_redraw_outdoor_weather(999);
} */

void main_page_redraw_time(rtc_date_time_t *time)
{
    char str[6];
    if (time->second % 2 == 0)
        snprintf(str, sizeof(str), "%02u:%02u", time->hour, time->minute);
    else
        snprintf(str, sizeof(str), "%02u %02u", time->hour, time->minute);
    st7789_show_string_72(72, 8, str, 0x0000, 0xFFFF);
}

void main_page_redraw_date(rtc_date_time_t *date)
{
    char str[11];
    snprintf(str, sizeof(str), "%04u/%02u/%02u", date->year, date->month, date->day);
    st7789_show_string_32(40, 77, str, 0x0000, 0xFFFF);
}

void main_page_redraw_weekday(rtc_date_time_t *date)
{
    char str[7];
    snprintf(str, sizeof(str), "星期%s",
             date->weekday == 1 ? "一" : date->weekday == 2 ? "二"
                                     : date->weekday == 3   ? "三"
                                     : date->weekday == 4   ? "四"
                                     : date->weekday == 5   ? "五"
                                     : date->weekday == 6   ? "六"
                                     : date->weekday == 7   ? "日"
                                                            : "星");
    st7789_show_cn_string_32(200, 78, str, 0x0000, 0xFFFF);
}

void main_page_redraw_inner_temperature(float temperature)
{
    char str[3] = {'-', '-'};
    if (temperature > -10.0f && temperature <= 100.0f)
        snprintf(str, 3, "%2.0f", temperature);
    st7789_show_string_32(30, 160, str, 0x0000, 0xFFFF);
}

void main_page_redraw_inner_humidity(float humidity)
{
    char str[3] = {'-', '-'};
    if (humidity > 0.0f && humidity <= 99.99f)
        snprintf(str, 3, "%2.0f", humidity);
    st7789_show_string_32(30, 190, str, 0x0000, 0xFFFF);
}

void main_page_redraw_outdoor_temperature(float temperature)
{
    char str[3] = {'-', '-'};
    if (temperature > -10.0f && temperature <= 100.0f)
        snprintf(str, 3, "%2.0f", temperature);
    st7789_show_string_32(180, 170, str, 0x0000, 0xFFFF);
}

void main_page_redraw_outdoor_weather(const int code)
{
    if (code == 0 || code == 2 || code == 38 || code == 3)
    {
        st7789_show_image(245, 175, &img_qingtian);
        st7789_show_cn_string_32(240, 140, "晴天", 0x0000, 0xFFFF);
    }
    else if (code == 4 || code == 1 || code == 5 || code == 6 || code == 7 || code == 8 || code == 9)
    {
        st7789_show_image(245, 175, &img_duoyun);
        st7789_show_cn_string_32(240, 140, "多云", 0x0000, 0xFFFF);
    }
    else if (code == 10 || code == 11 || code == 12 || code == 13 || code == 14 || code == 15 || code == 16 || code == 17 || code == 18 || code == 19)
    {
        st7789_show_image(245, 175, &img_yutian);
        st7789_show_cn_string_32(240, 140, "雨天", 0x0000, 0xFFFF);
    }
    else if (code == 20 || code == 21 || code == 22 || code == 23 || code == 24 || code == 25)
    {
        st7789_show_image(245, 175, &img_xuetian);
        st7789_show_cn_string_32(240, 140, "雪天", 0x0000, 0xFFFF);
    }
    else
    {
        st7789_show_image(245, 175, &img_duoyun);
        st7789_show_cn_string_32(240, 140, "多云", 0x0000, 0xFFFF);
    }
}
