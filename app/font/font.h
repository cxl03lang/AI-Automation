#ifndef __FONT_H
#define __FONT_H

// !"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\]^_`abcdefghijklmnopqrstuvwxyz{|}~

#include <stdint.h>

typedef struct
{
    const char *name;
    const uint8_t *model;
} font_chinese_t;

typedef struct
{
    const uint8_t *ascii_model;
    const char *ascii_map;
    const font_chinese_t *chinese;
    uint16_t size;
} font_t;

extern const font_t font14_maple_bold;
extern const font_t font16_maple_bold;
extern const font_t font20_maple_bold;
extern const font_t font32_maple_bold;
extern const font_t font45_maple_extra_bold;
extern const font_t font63_maple_bold;

#endif /* __FONT_H */
