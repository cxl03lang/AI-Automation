#include <string.h>
#include "ui.h"


void error_page_display(const char *msg)
{
	const uint16_t color_bg = mkcolor(131, 61, 61);
	ui_fill_color(0, 0, ST7789_WIDTH - 1, ST7789_HEIGHT - 1, color_bg);
	ui_draw_image(30, 28, &image_error_nezuko);
	
	uint16_t startx = 0;
	uint16_t len = strlen(msg) * font16_maple_bold.size / 2;
	if (len < ST7789_WIDTH)
		startx = (ST7789_WIDTH - len) / 2 + 1;
	ui_write_string(startx, 255, msg, mkcolor(255, 208, 0), color_bg, &font16_maple_bold);
}
