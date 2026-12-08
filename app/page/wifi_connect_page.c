#include "ui.h"
#include "app.h"

void connect_wifi_page_display(void)
{
	const uint16_t color_bg = mkcolor(180, 22, 22);
	ui_fill_color(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1, color_bg);
	ui_draw_image(56, 12, &image_wifi_connect);
	ui_write_string(87, 189, "WIFI", mkcolor(0, 0, 0), color_bg, &font32_maple_bold);
	ui_write_string(55, 237, "[" WIFI_SSID "]", mkcolor(0, 0, 0), color_bg, &font16_maple_bold);
	ui_write_string(74, 272, "¡¨Ω”÷–...", mkcolor(0, 0, 0), color_bg, &font20_maple_bold);
}
