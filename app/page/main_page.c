#include <stdio.h>
#include <string.h>
#include "app.h"
#include "page.h"
#include "rtc.h"
#include "ui.h"


static const uint16_t color_bg_time = mkcolor(255, 255, 255);
static const uint16_t color_bg_inner = mkcolor(136, 217, 234);
static const uint16_t color_bg_outdoor = mkcolor(253, 135, 75);



void main_page_display(void)
{
	const uint16_t color_bg = mkcolor(0, 0, 0);
	ui_fill_color(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1, color_bg);
	
	
	do{
		ui_fill_color(15, 15, 224, 154, mkcolor(255, 255, 255));
		
		//wifi图标
		ui_draw_image(15, 15, &image_wifi);
		
		//wifi_ssid
		main_page_redraw_wifi_ssid("OPPO Find X9 Pro");
		
		//时透
		ui_draw_image(15, 112, &image_others);
		
		//时间
		ui_write_string(34, 50, "--:--", mkcolor(167, 28, 28), color_bg_time, &font45_maple_extra_bold);
		
		//日期
		ui_write_string(81, 125, "----/-/-- ---", mkcolor(0, 0, 0), color_bg_time, &font16_maple_bold);
	} while(0);
	
	
	do{
		ui_fill_color(15, 165, 114, 304, color_bg_inner);
		ui_write_string(20, 172, "室内温湿度:", mkcolor(0, 68, 255), color_bg_inner, &font16_maple_bold);
		//室内温度
		main_page_redraw_inner_temperature(1000.8f);
		ui_write_string(75, 203, "C", mkcolor(0, 0, 0), color_bg_inner, &font32_maple_bold);
		//室内湿度
		main_page_redraw_inner_humidity(100.0f);
		ui_write_string(94, 267, "%", mkcolor(0, 0, 0), color_bg_inner, &font32_maple_bold);
	} while(0);
	
	
	do{ ui_fill_color(125, 165, 224, 304, color_bg_outdoor);
		main_page_redraw_city("厦门:");
		ui_draw_image(135, 238, &icon_wenduji);
		//天气图标
		main_page_redraw_outdoor_weather_icon(-1);
		//室外温度
		main_page_redraw_outdoor_temperature(100.0f);
		ui_write_string(175, 197, "C", mkcolor(0, 0, 0), color_bg_outdoor, &font32_maple_bold);
	} while(0);
	
}

void main_page_redraw_wifi_ssid(const char *ssid)
{
	char str[21];
	snprintf(str, 21, "%18s", ssid);
	ui_write_string(68, 27, ssid, mkcolor(0, 0, 0), color_bg_time, &font16_maple_bold);
}

void main_page_redraw_time(const rtc_date_time_t *time)
{
	//12:20
	char str[6] = "0";
	snprintf(str, sizeof(str), "%02hhu%c%02hhu", time->hour, time->second % 2 == 0 ? ':' : ' ', time->minute);
	ui_write_string(34, 50, str, mkcolor(167, 28, 28), color_bg_time, &font45_maple_extra_bold);
}

void main_page_redraw_date(const rtc_date_time_t *date)
{
	// 2026/08/09 星期一
	char str[18] = "0";
	snprintf(str, sizeof(str), "%04hu/%02hhu/%02hhu 星期%s", date->year, date->month, date->day,
		date->weekday == 1 ? "一" :
		date->weekday == 2 ? "二" :
		date->weekday == 3 ? "三" :
		date->weekday == 4 ? "四" :
		date->weekday == 5 ? "五" :
		date->weekday == 6 ? "六" :
		date->weekday == 7 ? "天" : "X");
	ui_write_string(81, 125, str, mkcolor(0, 0, 0), color_bg_time, &font16_maple_bold);
}

void main_page_redraw_inner_temperature(float temperature)
{
	char str[3] = {'-', '-'};
	if (temperature > -10.0f && temperature <100.0f)
		snprintf(str, sizeof(str), "%2.0f", temperature);
	ui_write_string(40, 203, str, mkcolor(0, 0, 0), color_bg_inner, &font32_maple_bold);
}

void main_page_redraw_inner_humidity(float humidity)
{
	char str[3] = {'-', '-'};
	if (humidity > 0.0f && humidity < 99.9f)
		snprintf(str, sizeof(str), "%2.0f", humidity);
	ui_write_string(30, 242, str, mkcolor(0, 0, 0), color_bg_inner, &font63_maple_bold);
}

void main_page_redraw_city(const char *city)
{
	ui_write_string(133, 171, city, mkcolor(255, 238, 0), color_bg_outdoor, &font16_maple_bold);
}

void main_page_redraw_outdoor_temperature(float temperature)
{
	char str[3] = {'-', '-'};
	if (temperature > -10.0f && temperature < 100.0f)
		snprintf(str, sizeof(str), "%2.0f", temperature);
	ui_write_string(140, 197, str, mkcolor(0, 0, 0), color_bg_outdoor, &font32_maple_bold);
}

void main_page_redraw_outdoor_weather_icon(const int code)
{
    const image_t *icon;
    if (code == 0 || code == 2 || code == 38)
        icon = &icon_qing;
    else if (code == 1 || code == 3)
        icon = &icon_yueliang;
    else if (code == 4 || code == 9)
        icon = &icon_yintian;
    else if (code == 5 || code == 6 || code == 7 || code == 8)
        icon = &icon_duoyun;
    else if (code == 10 || code == 13 || code == 14 || code == 15 || code == 16 || code == 17 || code == 18 || code == 19)
        icon = &icon_zhongyu;
    else if (code == 11 || code == 12)
        icon = &icon_leizhenyu;
    else if (code == 20 || code == 21 || code == 22 || code == 23 || code == 24 || code == 25)
        icon = &icon_zhongxue;
    else // 扬沙、龙卷风等
        icon = &icon_na;
    ui_draw_image(166, 240, icon);
}
