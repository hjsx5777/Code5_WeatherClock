#ifndef __IMAGE_H__
#define __IMAGE_H__

typedef struct
{
    uint16_t width;
    uint16_t height;
    const uint8_t *data;
} image_t;

#endif /*__IMAGE_H__*/
