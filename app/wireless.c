#include "tim_delay.h"
#include "esp_at.h"
#include "app.h"
#include "page.h"
#include "FreeRTOS.h"
#include "Task.h"
#include <stdio.h>

void wireless_init(void)
{	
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
	error_page_display("Wireless Init Failed");
	while(1)
	{
		printf("[AT] ERROR\n");
		tim_delay_ms(50);
	}
}

void wifi_wait_connect(void)
{
	printf("[WIFI connecting]\n");
	esp_at_connect_wifi(WIFI_SSID, WIFI_PASSWD, NULL);
	for(uint8_t t = 0; t < 10; t++)
	{
		vTaskDelay(pdMS_TO_TICKS(1000));
		esp_wifi_info_t wifi = {0};
		if (esp_at_get_wifi_info(&wifi) && wifi.connected)
		{
			printf("SSID:%s, BSSID:%s, Channel:%d, rssi:%d\n",
					wifi.ssid, wifi.bssid, wifi.channel, wifi.rssi);
			return;
		}
	}
	
	printf("[WIFI] Connect Timeout\n");
	error_page_display("wireless connect failed");
	while(1)
	{
		;
	}
	
}
