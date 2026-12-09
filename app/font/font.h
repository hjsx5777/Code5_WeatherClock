#ifndef __FONT_H__
#define __FONT_H__

#include <stdint.h>

// extern const uint8_t ascii_font_8x16[][16];
typedef struct
{
    uint16_t height;
    const uint8_t *model;
} font_t;

typedef struct
{
    char Index[3];
    uint8_t Msk[32];
} TypFnt16;

typedef struct
{
    char Index[3];
    uint8_t Msk[128];
} TypFnt32;

typedef struct
{
    char Index[2];
    uint8_t Msk[360];
} TypFntNum72;

#define total_chinese_num_16 11
extern const TypFnt16 cn_16x16[total_chinese_num_16];
#define total_chinese_num_32 24
extern const TypFnt32 cn_32x32[total_chinese_num_32];

#define total_cahr_num_72 13
extern const TypFntNum72 num_72x72[total_cahr_num_72];

extern const font_t font16;
extern const font_t font32;
extern const font_t font48;
extern const font_t font72;

#endif /*__FONT_H__*/
