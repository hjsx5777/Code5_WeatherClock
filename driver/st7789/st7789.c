#include "stm32f4xx.h"
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <st7789.h>
#include <cpu_tick.h>
#include <font.h>
#include "image.h"
#include "image_data.h"

bool st7789_write_command(uint8_t cmd);
bool st7789_write_data(uint8_t data);
bool st7789_set_window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
static void spi2_dma_init(void);

void st7789_init()
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = CS_pin | RESET_pin | DC_pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
    GPIO_Init(GPIOE, &GPIO_InitStructure);

    // 初始化完成后默认把片选，复位和dc拉高。片选为0：被选中；dc为0：发送类型是命令，1：发送类型是数据；复位为0：芯片复位，1：芯片正常工作
    GPIO_SetBits(CS_port, CS_pin);
    GPIO_SetBits(RESET_port, RESET_pin);
    GPIO_SetBits(DC_port, DC_pin);

    // SPI的SDA和SCK初始化配置，复用SPI2
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource13, GPIO_AF_SPI2);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource15, GPIO_AF_SPI2);

    SPI_InitTypeDef SPI_InitStruct;
    SPI_StructInit(&SPI_InitStruct);
    SPI_InitStruct.SPI_Direction = SPI_Direction_2Lines_FullDuplex;
    SPI_InitStruct.SPI_Mode = SPI_Mode_Master;
    SPI_InitStruct.SPI_DataSize = SPI_DataSize_8b;
    SPI_InitStruct.SPI_CPOL = SPI_CPOL_Low;
    SPI_InitStruct.SPI_CPHA = SPI_CPHA_1Edge;
    SPI_InitStruct.SPI_NSS = SPI_NSS_Soft; // 软件控制片选
    SPI_InitStruct.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_4;
    SPI_InitStruct.SPI_FirstBit = SPI_FirstBit_MSB;

    SPI_Init(SPI2, &SPI_InitStruct);
    SPI_Cmd(SPI2, ENABLE);

    // 1. 硬件复位
    GPIO_SetBits(RESET_port, RESET_pin);
    GPIO_ResetBits(RESET_port, RESET_pin);
    cpu_delay_ms(40);
    GPIO_SetBits(RESET_port, RESET_pin);
    cpu_delay_ms(120);

    // 2. 软件初始化序列
    GPIO_ResetBits(CS_port, CS_pin); // 拉低 CS，开启传输

    st7789_write_command(0x11); // Sleep Out (退出睡眠)
    cpu_delay_ms(120);          // 必须等待 120ms

    // --- 显存与像素格式 ---
    st7789_write_command(0x36); // MADCTL: Memory Data Access Control
    st7789_write_data(0x70);    // 竖屏：0x00,横屏：0x70

    st7789_write_command(0x3A); // COLMOD: Interface Pixel Format
    st7789_write_data(0x05);    // 16-bit/pixel (RGB565)

    // --- 帧率与电源控制参数（解决花屏关键！） ---
    st7789_write_command(0xB2); // PORCTRL: Porch Setting
    st7789_write_data(0x0C);
    st7789_write_data(0x0C);
    st7789_write_data(0x00);
    st7789_write_data(0x33);
    st7789_write_data(0x33);

    st7789_write_command(0xB7); // GCTRL: Gate Control
    st7789_write_data(0x35);

    st7789_write_command(0xBB); // VCOMS: VCOM Setting
    st7789_write_data(0x19);

    st7789_write_command(0xC0); // LCMCTRL: LCM Control
    st7789_write_data(0x2C);

    st7789_write_command(0xC2); // VDVVRHEN: VDV and VRH Command Enable
    st7789_write_data(0x01);

    st7789_write_command(0xC3); // VRHS: VRH Set
    st7789_write_data(0x12);

    st7789_write_command(0xC4); // VDVS: VDV Set
    st7789_write_data(0x20);

    st7789_write_command(0xC6); // FRCTRL2: Frame Rate Control in Normal Mode
    st7789_write_data(0x0F);    // 60Hz 帧率

    st7789_write_command(0xD0); // PWCTRL1: Power Control 1
    st7789_write_data(0xA4);
    st7789_write_data(0xA1);

    // --- 开启显示与反色控制 ---
    st7789_write_command(0x20); // INVON: Display Inversion On (IPS屏/常白屏关键) 注：关闭反色20
    st7789_write_command(0x29); // DISPON: Display On (开启显示)
    cpu_delay_ms(120);

    GPIO_SetBits(CS_port, CS_pin); // 拉高 CS，结束传输
    spi2_dma_init();
}

/* ================= CP1：DMA 搬运 ================= */

static void spi2_dma_init(void)
{
    DMA_InitTypeDef d;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);

    DMA_DeInit(DMA1_Stream4);
    DMA_StructInit(&d);
    d.DMA_Channel = DMA_Channel_0; /* SPI2_TX 固定走 Channel 0 */
    d.DMA_PeripheralBaseAddr = (uint32_t)&SPI2->DR;
    d.DMA_Memory0BaseAddr = (uint32_t)0;
    d.DMA_DIR = DMA_DIR_MemoryToPeripheral;
    d.DMA_BufferSize = 0;
    d.DMA_PeripheralInc = DMA_PeripheralInc_Disable;
    d.DMA_MemoryInc = DMA_MemoryInc_Enable;
    d.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    d.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;
    d.DMA_Mode = DMA_Mode_Normal;
    d.DMA_Priority = DMA_Priority_High;
    d.DMA_FIFOMode = DMA_FIFOMode_Disable;
    d.DMA_FIFOThreshold = DMA_FIFOThreshold_1QuarterFull;
    d.DMA_MemoryBurst = DMA_MemoryBurst_Single;
    d.DMA_PeripheralBurst = DMA_PeripheralBurst_Single;
    DMA_Init(DMA1_Stream4, &d);
}

/* 阻塞式：返回时总线一定空闲，所以外面照旧可以立刻拉 CS */
static void spi2_dma_write(const void *buf, uint32_t len)
{
    if (len == 0)
        return;

    DMA_Cmd(DMA1_Stream4, DISABLE);
    while (DMA_GetCmdStatus(DMA1_Stream4) != DISABLE)
        ; /* 必须等 EN 位真的清零，才能改 NDTR/M0AR */

    DMA_ClearFlag(DMA1_Stream4, DMA_FLAG_TCIF4 | DMA_FLAG_HTIF4 |
                                    DMA_FLAG_TEIF4 | DMA_FLAG_DMEIF4 | DMA_FLAG_FEIF4);

    DMA1_Stream4->M0AR = (uint32_t)buf;
    DMA1_Stream4->NDTR = len;

    SPI_I2S_DMACmd(SPI2, SPI_I2S_DMAReq_Tx, ENABLE);
    DMA_Cmd(DMA1_Stream4, ENABLE);

    while (DMA_GetFlagStatus(DMA1_Stream4, DMA_FLAG_TCIF4) == RESET)
        ; /* DMA 搬完了 */
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) == SET)
        ; /* 最后一个字节也真正移出去了（关键） */

    DMA_Cmd(DMA1_Stream4, DISABLE);
    SPI_I2S_DMACmd(SPI2, SPI_I2S_DMAReq_Tx, DISABLE);
    DMA_ClearFlag(DMA1_Stream4, DMA_FLAG_TCIF4);
}

/* 把 RGB565 颜色按「高字节在前」摆进字节缓冲区，屏幕上就是你想要的颜色 */
static void spi2_fill_color(uint8_t *buf, uint16_t color, uint32_t px)
{
    for (uint32_t i = 0; i < px; i++)
    {
        buf[i * 2] = (uint8_t)(color >> 8); /* 高字节先放 */
        buf[i * 2 + 1] = (uint8_t)(color & 0xFF);
    }
}

void st7789_dma_test(void)
{
    static uint8_t band[2560]; /* 320 × 4 像素 = 2560 字节 */

    spi2_fill_color(band, 0xF800, 1280); /* 1280 个像素 */

    GPIO_ResetBits(CS_port, CS_pin);
    st7789_set_window(0, 118, 319, 121); /* 全宽，屏幕中间 4 行 */
    GPIO_SetBits(DC_port, DC_pin);
    spi2_dma_write(band, sizeof(band)); /* 一次搬完 2560 字节 */
    GPIO_SetBits(CS_port, CS_pin);
}

bool st7789_senddata(uint8_t reg)
{
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_TXE) == RESET)
        ;
    SPI_SendData(SPI2, reg);
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) == SET)
        ;
    for (volatile int i = 0; i < 10; i++)
        ;
    return true;
}

bool st7789_write_command(uint8_t cmd) // 发送单个指令
{
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) == SET)
        ; // 确保上一帧彻底发完
    GPIO_ResetBits(DC_port, DC_pin);
    st7789_senddata(cmd);
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) == SET)
        ; // 确保命令字节完整发出后再允许后续操作
    return true;
}

bool st7789_write_data(uint8_t data) // 发送单个数据
{
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) == SET)
        ; // 确保上一帧彻底发完
    GPIO_SetBits(DC_port, DC_pin);
    st7789_senddata(data);
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_BSY) == SET)
        ; // 确保数据字节完整发出
    return true;
}

bool st7789_write_buff(uint8_t *buff, uint16_t len) // 发送批量数据
{
    GPIO_SetBits(DC_port, DC_pin);
    for (uint16_t i = 0; i < len; i++)
    {
        st7789_senddata(buff[i]);
    }
    return true;
}

bool st7789_write_column(uint16_t x_start, uint16_t x_end) // 发送列数据
{
    st7789_write_command(0x2A);
    st7789_write_data(x_start >> 8);
    st7789_write_data(x_start & 0xFF);
    st7789_write_data(x_end >> 8);
    st7789_write_data(x_end & 0xFF);
    return true;
}

bool st7789_write_row(uint16_t y_start, uint16_t y_end) // 发送行数据
{
    st7789_write_command(0x2B);
    st7789_write_data(y_start >> 8);
    st7789_write_data(y_start & 0xFF);
    st7789_write_data(y_end >> 8);
    st7789_write_data(y_end & 0xFF);
    return true;
}

bool st7789_set_window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2) // 划定窗口并启动显存写入
{
    st7789_write_column(x1, x2);
    st7789_write_row(y1, y2);
    st7789_write_command(0x2C);
    return true;
}

/* bool st7789_fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    GPIO_ResetBits(CS_port, CS_pin); // 打开片选

    st7789_set_window(x1, y1, x2, y2);
    uint32_t total_pixel = (x2 - x1 + 1) * (y2 - y1 + 1); // 屏幕规格为240*320=76,800 > 65,535，所以用32位防止全屏填充时溢出（42.9亿）
    for (uint32_t i = 0; i < total_pixel; i++)
    {
        st7789_write_data(color >> 8);
        st7789_write_data(color & 0xFF);
    }

    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}
 */

bool st7789_fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    static uint8_t line[320 * 2]; /* 一行最多 320 像素 = 640 字节 */
    uint16_t w = x2 - x1 + 1;

    if (w > 320)
        return false;

    spi2_fill_color(line, color, w); /* 第三个参数是像素数，只准备一次 */

    GPIO_ResetBits(CS_port, CS_pin);
    st7789_set_window(x1, y1, x2, y2);
    GPIO_SetBits(DC_port, DC_pin); /* set_window 最后发的是命令，切回数据 */

    for (uint16_t y = y1; y <= y2; y++)
        spi2_dma_write(line, (uint32_t)w * 2); /* 每次只发 w*2 字节！ */

    GPIO_SetBits(CS_port, CS_pin);

    return true;
}

bool st7789_show_char_32(uint16_t x, uint16_t y, char ch, uint16_t fc, uint16_t bc)
{
    GPIO_ResetBits(CS_port, CS_pin); // 打开片选
    uint16_t temp;
    uint8_t i, j;

    uint32_t char_offset = (ch - ' ') * font32.height * 2;

    st7789_set_window(x, y, x + 16 - 1, y + font32.height - 1);

    for (i = 0; i < font32.height; i++)
    {
        temp = (font32.model[char_offset + i * 2] << 8) | font32.model[char_offset + i * 2 + 1];
        for (j = 0; j < 16; j++) // font32：16
        {
            if (temp & (0x8000 >> j))
            {
                st7789_write_data(fc >> 8);
                st7789_write_data(fc & 0xFF);
            }
            else
            {
                st7789_write_data(bc >> 8);
                st7789_write_data(bc & 0xFF);
            }
        }
    }
    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}

bool st7789_show_string_32(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc)
{
    GPIO_ResetBits(CS_port, CS_pin); // 打开片选
    uint16_t x0 = x;

    while (*str != '\0')
    {
        if (*str == '\n')
        {
            x = x0;
            y += 32;
        }
        else
        {
            st7789_show_char_32(x, y, *str, fc, bc);
            x += 16;
        }
        str++;
    }

    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}

bool st7789_show_char_16(uint16_t x, uint16_t y, char ch, uint16_t fc, uint16_t bc)
{
    GPIO_ResetBits(CS_port, CS_pin); // 打开片选
    uint8_t temp;
    uint8_t i, j;

    uint32_t char_offset = (ch - ' ') * font16.height;

    st7789_set_window(x, y, x + 8 - 1, y + font16.height - 1);

    for (i = 0; i < font16.height; i++)
    {
        temp = font16.model[char_offset + i];
        for (j = 0; j < 8; j++)
        {
            if (temp & (0x80 >> j))
            {
                st7789_write_data(fc >> 8);
                st7789_write_data(fc & 0xFF);
            }
            else
            {
                st7789_write_data(bc >> 8);
                st7789_write_data(bc & 0xFF);
            }
        }
    }
    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}

bool st7789_show_string_16(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc)
{
    GPIO_ResetBits(CS_port, CS_pin); // 打开片选
    uint16_t x0 = x;

    while (*str != '\0')
    {
        if (*str == '\n')
        {
            x = x0;
            y += 16;
        }
        else
        {
            st7789_show_char_16(x, y, *str, fc, bc);
            x += 8;
        }
        str++;
    }

    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}

bool st7789_show_chinese_16(uint16_t x, uint16_t y, const char *cn_str, uint16_t fc, uint16_t bc)
{
    uint8_t i, j, k;
    uint16_t temp;
    uint8_t find_flag = 0;

    for (i = 0; i < total_chinese_num_16; i++)
    {
        if (strcmp(cn_16x16[i].Index, cn_str) == 0)
        {
            find_flag = 1;
            break;
        }
    }
    if (!find_flag)
    {
        return false;
    }

    GPIO_ResetBits(CS_port, CS_pin); // 打开片选

    st7789_set_window(x, y, x + 16 - 1, y + 16 - 1);
    for (k = 0; k < 16; k++)
    {
        temp = (cn_16x16[i].Msk[k * 2] << 8) | cn_16x16[i].Msk[k * 2 + 1];
        for (j = 0; j < 16; j++)
        {
            if (temp & (0x8000 >> j))
            {
                st7789_write_data(fc >> 8);   // 颜色数据为16位，这里发的是高八位
                st7789_write_data(fc & 0xFF); // 这里发的是低八位
            }
            else
            {
                st7789_write_data(bc >> 8);
                st7789_write_data(bc & 0xFF);
            }
        }
    }

    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}

bool st7789_show_cn_string_16(uint16_t x, uint16_t y, const char *cn_str, uint16_t fc, uint16_t bc)
{
    GPIO_ResetBits(CS_port, CS_pin); // 打开片选
    uint16_t x0 = x;
    char single_cn[3] = {0}; // 用于存放单个汉字字符串（例如 {"炼", "\0"}）

    while (*cn_str != '\0')
    {
        if (*cn_str == '\n')
        {
            x = x0;
            y += 16;
            cn_str += 1; // \n 只有 1 个字节，只偏移 1 位
        }
        else
        {
            single_cn[0] = *cn_str;
            single_cn[1] = *(cn_str + 1);
            single_cn[2] = '\0';
            st7789_show_chinese_16(x, y, single_cn, fc, bc);
            x += 16;
            cn_str += 2;
        }
    }

    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}

/*
void st7789_show_image(uint16_t x, uint16_t y, const image_t *img)
{
    GPIO_ResetBits(CS_port, CS_pin); // 打开片选
    uint32_t i;
    uint32_t total_bytes = (uint32_t)img->width * img->height * 2;

    st7789_set_window(x, y, img->width + x - 1, img->height + y - 1);

    for (i = 0; i < total_bytes; i++)
    {
        st7789_write_data(img->data[i]);
    }

    GPIO_SetBits(CS_port, CS_pin); // 关闭片选
}
 */

void st7789_show_image(uint16_t x, uint16_t y, const image_t *img)
{
    uint32_t total = (uint32_t)img->width * img->height * 2;
    uint32_t offset = 0;

    GPIO_ResetBits(CS_port, CS_pin);
    st7789_set_window(x, y, img->width + x - 1, img->height + y - 1);
    GPIO_SetBits(DC_port, DC_pin);

    while (offset < total)
    {
        uint32_t chunk = total - offset;
        if (chunk > 65535)
            chunk = 65535;
        spi2_dma_write(img->data + offset, chunk);
        offset += chunk;
    }

    GPIO_SetBits(CS_port, CS_pin);
}

bool st7789_show_chinese_32(uint16_t x, uint16_t y, const char *cn_str, uint16_t fc, uint16_t bc)
{
    uint8_t i, j, k;
    uint32_t temp;
    uint8_t find_flag = 0;

    for (i = 0; i < total_chinese_num_32; i++)
    {
        if (strcmp(cn_32x32[i].Index, cn_str) == 0)
        {
            find_flag = 1;
            break;
        }
    }
    if (!find_flag)
    {
        return false;
    }

    GPIO_ResetBits(CS_port, CS_pin); // 打开片选

    st7789_set_window(x, y, x + 32 - 1, y + 32 - 1);
    for (k = 0; k < 32; k++)
    {
        temp = (cn_32x32[i].Msk[k * 4] << 24) | (cn_32x32[i].Msk[k * 4 + 1] << 16) | (cn_32x32[i].Msk[k * 4 + 2] << 8) | cn_32x32[i].Msk[k * 4 + 3];
        for (j = 0; j < 32; j++)
        {
            if (temp & (0x80000000 >> j))
            {
                st7789_write_data(fc >> 8);   // 颜色数据为16位，这里发的是高八位
                st7789_write_data(fc & 0xFF); // 这里发的是低八位
            }
            else
            {
                st7789_write_data(bc >> 8);
                st7789_write_data(bc & 0xFF);
            }
        }
    }

    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}

bool st7789_show_cn_string_32(uint16_t x, uint16_t y, const char *cn_str, uint16_t fc, uint16_t bc)
{
    GPIO_ResetBits(CS_port, CS_pin); // 打开片选
    uint16_t x0 = x;
    char single_cn[3] = {0}; // 用于存放单个汉字字符串（例如 {"炼", "\0"}）

    while (*cn_str != '\0')
    {
        if (*cn_str == '\n')
        {
            x = x0;
            y += 32;
            cn_str += 1; // \n 只有 1 个字节，只偏移 1 位
        }
        else
        {
            single_cn[0] = *cn_str;
            single_cn[1] = *(cn_str + 1);
            single_cn[2] = '\0';
            st7789_show_chinese_32(x, y, single_cn, fc, bc);
            x += 32;
            cn_str += 2;
        }
    }

    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}

bool st7789_show_char_72(uint16_t x, uint16_t y, char ch, uint16_t fc, uint16_t bc)
{
    uint8_t i, j, k, n;
    uint8_t temp;
    uint8_t find_flag = 0;

    for (i = 0; i < total_cahr_num_72; i++)
    {
        if (num_72x72[i].Index[0] == ch)
        {
            find_flag = 1;
            break;
        }
    }
    if (!find_flag)
    {
        return false;
    }

    GPIO_ResetBits(CS_port, CS_pin); // 打开片选

    st7789_set_window(x, y, x + 40 - 1, y + 72 - 1);
    for (k = 0; k < 72; k++)
    {
        for (j = 0; j < 5; j++)
        {
            temp = num_72x72[i].Msk[k * 5 + j];
            for (n = 0; n < 8; n++)
            {
                if (temp & (0x80 >> n))
                {
                    st7789_write_data(fc >> 8);
                    st7789_write_data(fc & 0xFF);
                }
                else
                {
                    st7789_write_data(bc >> 8);
                    st7789_write_data(bc & 0xFF);
                }
            }
        }
    }

    GPIO_SetBits(CS_port, CS_pin); // 关闭片选

    return true;
}

bool st7789_show_string_72(uint16_t x, uint16_t y, const char *str, uint16_t fc, uint16_t bc)
{
    while (*str != '\0')
    {
        st7789_show_char_72(x, y, *str, fc, bc);
        x += 40;
        str++;
    }
    return true;
}
