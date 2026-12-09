#ifndef __ST7789_H__
#define __ST7789_H__

#include <stdint.h>
#include <stdbool.h>
#include "image.h"
#include "image_data.h"

#define ST7789_WIDTH 240
#define ST7789_HEIGHT 320

#define CS_port GPIOE
#define CS_pin GPIO_Pin_2

#define RESET_port GPIOE
#define RESET_pin GPIO_Pin_3

#define DC_port GPIOE
#define DC_pin GPIO_Pin_4

void st7789_init(void);

bool st7789_fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
bool st7789_show_char_32(uint16_t x, uint16_t y, char ch, uint16_t fc, uint16_t bc);
bool st7789_show_string_32(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc);
bool st7789_show_char_16(uint16_t x, uint16_t y, char ch, uint16_t fc, uint16_t bc);
bool st7789_show_string_16(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc);
bool st7789_show_chinese_16(uint16_t x, uint16_t y, const char *cn_str, uint16_t fc, uint16_t bc);
bool st7789_show_cn_string_16(uint16_t x, uint16_t y, const char *cn_str, uint16_t fc, uint16_t bc);
bool st7789_show_chinese_32(uint16_t x, uint16_t y, const char *cn_str, uint16_t fc, uint16_t bc);
bool st7789_show_cn_string_32(uint16_t x, uint16_t y, const char *cn_str, uint16_t fc, uint16_t bc);
bool st7789_show_char_72(uint16_t x, uint16_t y, char ch, uint16_t fc, uint16_t bc);
bool st7789_show_string_72(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc);
void st7789_show_image(uint16_t x, uint16_t y, const image_t *img);
void st7789_dma_test(void);
/*?(Black),?,0x0000,"(0, 0, 0)"
°×?? (White),?,0xFFFF,"(255, 255, 255)"
???ì (Red),?,0xF800,"(255, 0, 0)"
???? (Green),?,0x07E0,"(0, 255, 0)"
???? (Blue),?,0x001F,"(0, 0, 255)"
?? (Yellow),?,0xFFE0,"(255, 255, 0)"
?à/?·?? (Cyan),?,0x07FF,"(0, 255, 255)"
?ó?ì/×??ì (Magenta),?,0xF81F,"(255, 0, 255)"
???? (Gray),?,0x7BEF,"(128, 128, 128)"
???? (Orange),?,0xFD20,"(255, 165, 0)"*/
#endif /* __ST7789_H__*/
