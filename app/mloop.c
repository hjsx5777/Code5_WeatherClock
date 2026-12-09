#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "led_desc.h"
#include "led.h"
#include "font.h"
#include "image.h"
#include "image_data.h"
#include "esp32.h"
#include "board.h"
#include "welcome_page.h"
#include "cpu_tick.h"
#include "wifi.h"
#include "aht20.h"

static const char *weather_url = "https://api.seniverse.com/v3/weather/now.json?key=SvODduozTPbWwZj9k&location=WQY1BBWVNM4Q&language=en&unit=c";

#define MILLISECONDS(x) (x)
#define SECONDS(x) MILLISECONDS((x) * 1000)
#define MINUTES(x) SECONDS((x) * 60)
#define HOURS(x) MINUTES((x) * 60)
#define DAYS(x) HOURS((x) * 24)

#define TIME_SYNC_INTERVAL DAYS(1)
#define WIFI_UPDATE_INTERVAL SECONDS(5)
#define TIME_UPDATE_INTERVAL SECONDS(1)
#define INNER_UPDATE_INTERVAL SECONDS(3)
#define OUTDOOR_UPDATE_INTERVAL MINUTES(10)

static uint32_t time_sync_delay;
static uint32_t wifi_update_delay;
static uint32_t time_update_delay;
static uint32_t inner_update_delay;
static uint32_t outdoor_update_delay;

typedef enum
{
    OUTDOOR_IDLE = 0,
    OUTDOOR_WAIT
} outdoor_state_t;

static outdoor_state_t outdoor_state = OUTDOOR_IDLE;
static uint32_t outdoor_t0;

void cpu_periodic_callback(void)
{
    if (time_sync_delay > 0)
        time_sync_delay--;
    if (wifi_update_delay > 0)
        wifi_update_delay--;
    if (time_update_delay > 0)
        time_update_delay--;
    if (inner_update_delay > 0)
        inner_update_delay--;
    if (outdoor_update_delay > 0)
        outdoor_update_delay--;
}

void main_loop_init(void)
{
    cpu_register_periodic_callback(cpu_periodic_callback);
}

static void time_sync(void)
{
    if (time_sync_delay > 0)
        return;
    time_sync_delay = TIME_SYNC_INTERVAL;
    esp_date_time_t esp_date = {0};
    if (!esp_at_sntp_get_time(&esp_date))
    {
        printf("[SNTP] get time failed\n");
        time_sync_delay = SECONDS(5);
        return;
    }

    if (esp_date.year < 2000)
    {
        printf("[SNTP] invalid date\n");
        time_sync_delay = SECONDS(5);
        return;
    }

    printf("[SNTP] sync_time: %04u-%02u-%02u %02u:%02u:%02u (%d)\n", esp_date.year, esp_date.month, esp_date.day, esp_date.hour, esp_date.minute, esp_date.second, esp_date.weekday);

    rtc_date_time_t rtc_date = {0};
    rtc_date.year = esp_date.year;
    rtc_date.month = esp_date.month;
    rtc_date.day = esp_date.day;
    rtc_date.hour = esp_date.hour;
    rtc_date.minute = esp_date.minute;
    rtc_date.second = esp_date.second;
    rtc_date.weekday = esp_date.weekday;
    rtc_set_time(&rtc_date);

    time_update_delay = 10;
}

static void time_update(void)
{
    if (time_update_delay > 0)
        return;
    time_update_delay = TIME_UPDATE_INTERVAL;
    static rtc_date_time_t last_date = {0};
    rtc_date_time_t date;
    rtc_get_time(&date);

    if (last_date.hour != date.hour || last_date.minute != date.minute || last_date.second != date.second)
    {
        main_page_redraw_time(&date);
    }

    if (last_date.year != date.year || last_date.month != date.month || last_date.day != date.day || last_date.weekday != date.weekday)
    {
        main_page_redraw_date(&date);
        main_page_redraw_weekday(&date);
    }

    memcpy(&last_date, &date, sizeof(rtc_date_time_t));
}

static void inner_update(void)
{
    if (inner_update_delay > 0)
        return;
    inner_update_delay = INNER_UPDATE_INTERVAL;
    float temperature = 0.0f;
    float humidity = 0.0f;
    if (aht20_start_measurement())
    {
        aht20_read_data(&temperature, &humidity);
    }
    main_page_redraw_inner_temperature(temperature);
    main_page_redraw_inner_humidity(humidity);
}

/* static void outdoor_update(void)
{
    if (outdoor_update_delay > 0)
        return;
    outdoor_update_delay = OUTDOOR_UPDATE_INTERVAL;
    weather_info_t weather = {0};
    uint32_t t0 = (uint32_t)cpu_get_us();
    const char *weather_http_response = esp_at_http_get(weather_url);
    uint32_t t1 = (uint32_t)cpu_get_us();
    printf("[NET] http: %u us\n", t1 - t0);
    if (weather_http_response == NULL)
    {
        printf("[WEATHER] http error\n");
        return;
    }

    if (!parse_seniverse_response(weather_http_response, &weather))
    {
        printf("[WEAHTER] parse failed\n");
        return;
    }
    main_page_redraw_outdoor_temperature(weather.temperature);
    main_page_redraw_outdoor_weather(weather.weather_code);
} */

static void outdoor_update(void)
{
    const char *resp;

    /* ---- 空闲：到点了就发请求，然后立刻返回 ---- */
    if (outdoor_state == OUTDOOR_IDLE)
    {
        if (outdoor_update_delay > 0)
            return;

        outdoor_update_delay = OUTDOOR_UPDATE_INTERVAL;

        if (!esp_at_http_start(weather_url))
            return;

        outdoor_t0 = (uint32_t)cpu_get_us();
        outdoor_state = OUTDOOR_WAIT;
        return;
    }

    /* ---- 等待：每次主循环来看一眼，没到就马上走 ---- */
    switch (esp_at_http_poll(&resp))
    {
    case AT_HTTP_WAITING:
        return; /* ← 主循环在这里不被卡住 */

    case AT_HTTP_FAILED:
        outdoor_state = OUTDOOR_IDLE;
        printf("[WEATHER] http failed (%u us)\n", (uint32_t)cpu_get_us() - outdoor_t0);
        return;

    case AT_HTTP_DONE:
    {
        weather_info_t weather = {0};

        outdoor_state = OUTDOOR_IDLE;
        printf("[NET] http: %u us\n", (uint32_t)cpu_get_us() - outdoor_t0);

        if (!parse_seniverse_response(resp, &weather))
        {
            printf("[WEATHER] parse failed\n");
            return;
        }
        main_page_redraw_outdoor_temperature(weather.temperature);
        main_page_redraw_outdoor_weather(weather.weather_code);
        return;
    }
    }
}

void main_loop(void)
{
    time_sync();
    time_update();
    inner_update();
    outdoor_update();
}
