#include "ui.h"


void welcome_page_display(void)
{
	const uint16_t color_bg = mkcolor(200, 178, 178);
	ui_fill_color(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1, color_bg);
	ui_draw_image(60, 50, &image_nezuko);
	ui_write_string(8, 13, "ÃÏ∆¯ ±÷”", mkcolor(92, 10, 10), color_bg, &font32_maple_bold);
	ui_write_string(40, 258, "loading...", mkcolor(0, 0, 0), color_bg, &font32_maple_bold);
}
