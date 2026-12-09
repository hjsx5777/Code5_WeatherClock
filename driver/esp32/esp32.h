#ifndef __ESP_AT_H__
#define __ESP_AT_H__

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    char ssid[64];
    char bssid[18];
    int channel;
    int rssi;
    bool connected;
} esp_wifi_info_t;

typedef struct
{
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
    uint8_t weekday;
} esp_date_time_t;

typedef struct
{
    char city[32];
    char loaction[128];
    char weather[16];
    int weather_code;
    float temperature;
} weather_info_t;

bool esp_at_init(void);
bool esp_at_wait_ready(uint32_t timeout);
bool esp_at_write_command(const char *command, uint32_t timeout);
const char *esp_at_get_response(void);
bool esp_at_wifi_init(void);
bool esp_at_connect_wifi(const char *ssid, const char *pwd, const char *mac);
bool esp_at_get_wifi_info(esp_wifi_info_t *info);
bool wifi_is_connected(void);
bool esp_at_sntp_init(void);
bool esp_at_sntp_get_time(esp_date_time_t *date);
const char *esp_at_http_get(const char *url);
bool parse_seniverse_response(const char *response, weather_info_t *info);


#endif /* __ESP_AT_H__ */
