#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include "cpu_tick.h"
#include "esp32.h"
#include "welcome_page.h"
#include "wifi.h"

void wifi_init(void)
{
    cpu_delay_ms(1000);
    if (!esp_at_init())
    {
        printf("[AT] init failed\n");
        goto err;
    }
    printf("[AT] inited\n");

    if (!esp_at_wifi_init())
    {
        printf("[WIFI] init failed\n");
        goto err;
    }
    printf("[WIFI] inited\n");

    if (!esp_at_sntp_init())
    {
        printf("[SNTP] init failed\n");
        goto err;
    }
    printf("[SNTP] inited\n");
    return;

err:
    err_page_display();
    while (1)
    {
        ;
    }
}

void wifi_wait_connected(void)
{
    printf("[WIFI] connecting\n");
    esp_at_connect_wifi("fanfan", "59995999", NULL);

    for (uint32_t t = 0; t < 10 * 1000; t += 1000)
    {
        cpu_delay_ms(100);
        esp_wifi_info_t wifi = {0};
        if (esp_at_get_wifi_info(&wifi) && wifi.connected)
        {
            printf("[WIFI] Connected\n");
            printf("[WIFI] SSID: %s, BSSID: %s, Channel: %d, RSSI: %d\n",
                   wifi.ssid, wifi.bssid, wifi.channel, wifi.rssi);
            return;
        }
    }

    printf("[WIFI] Connection Timeout\n");
    // err_page_display();
    while (1)
    {
        ;
    }
}
