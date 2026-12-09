#include <aht20.h>
#include <stm32f4xx.h>
#include <cpu_tick.h>
#include <stdio.h>

#define I2C_CHECK_EVENT(EVENT, TIMEOUT)                     \
    do                                                      \
    {                                                       \
        uint32_t timeout = TIMEOUT;                         \
        while (!I2C_CheckEvent(I2C2, EVENT) && timeout > 0) \
        {                                                   \
            cpu_delay_ms(10);                               \
            timeout -= 10;                                  \
        }                                                   \
        if (timeout <= 0)                                   \
            return false;                                   \
    } while (0)

static bool aht20_write(uint8_t *data, uint16_t len)
{
    I2C_GenerateSTART(I2C2, ENABLE);
    I2C_CHECK_EVENT(I2C_EVENT_MASTER_MODE_SELECT, 1000);
    I2C_Send7bitAddress(I2C2, 0x70, I2C_Direction_Transmitter);
    I2C_CHECK_EVENT(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED, 1000);
    for (uint8_t i = 0; i < len; i++)
    {
        I2C_SendData(I2C2, data[i]);
        I2C_CHECK_EVENT(I2C_EVENT_MASTER_BYTE_TRANSMITTED, 1000);
    }
    I2C_GenerateSTOP(I2C2, ENABLE);

    return true;
}

static bool aht20_read(uint8_t *data, uint16_t len)
{
    I2C_GenerateSTART(I2C2, ENABLE);
    I2C_CHECK_EVENT(I2C_EVENT_MASTER_MODE_SELECT, 1000);
    I2C_Send7bitAddress(I2C2, 0x71, I2C_Direction_Receiver); // 设备地址为7位，总线上传输的信号为8位，七位左移，第八位为读写位，0代表写，1代表读。地址：0111 000，写：0111 0000，读：0111 0001
    I2C_CHECK_EVENT(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED, 1000);
    for (uint8_t i = 0; i < len; i++)
    {
        if (i == (len - 1)) // 最后一字节时停止应答，所以结束的检测放在最前面，防止接收最后一位的时候把下一个字节的应答发出去了
        {
            I2C_AcknowledgeConfig(I2C2, DISABLE);
        }
        I2C_CHECK_EVENT(I2C_EVENT_MASTER_BYTE_RECEIVED, 1000);
        data[i] = I2C_ReceiveData(I2C2);
    }
    I2C_GenerateSTOP(I2C2, ENABLE);
    I2C_AcknowledgeConfig(I2C2, ENABLE);

    return true;
}
static bool aht20_hw_init(void)
{
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10 | GPIO_Pin_11;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_InitStructure.GPIO_Speed = GPIO_High_Speed;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource10, GPIO_AF_I2C2);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource11, GPIO_AF_I2C2);

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C2, ENABLE);
    I2C_InitTypeDef I2C_InitStructure;
    I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
    I2C_InitStructure.I2C_ClockSpeed = 100000;
    I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
    I2C_InitStructure.I2C_OwnAddress1 = 0x00;
    I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
    I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C2, &I2C_InitStructure);
    I2C_Cmd(I2C2, ENABLE);

    return true;
}

bool aht20_init()
{
    aht20_hw_init();

    cpu_delay_ms(40);

    uint8_t status = 0;
    if (!aht20_read(&status, 1))
    {
        return false;
    }

    if ((status & 0x08) == 0)
    {
        uint8_t initcmd[3] = {0xBE, 0X08, 0X00};

        if (!aht20_write(initcmd, 3))
        {
            return false;
        }
        cpu_delay_ms(10);

        if (!aht20_read(&status, 1) || (status & 0x08) == 0)
        {
            return false;
        }
    }
    return true;
}

bool aht20_start_measurement()
{
    uint8_t startcmd[3] = {0xAC, 0x33, 0x00};

    if (!aht20_write(startcmd, 3))
    {
        return false;
    }

    cpu_delay_ms(80);

    return true;
}

bool aht20_read_data(float *temprature, float *humidity)
{
    uint8_t data[6];

    if (!aht20_read(data, 6))
    {
        return false;
    }

    uint32_t raw_humidity = ((uint32_t)data[1] << 12) | ((uint32_t)data[2] << 4) | (data[3] >> 4);
    uint32_t raw_temprature = ((uint32_t)(data[3] & 0x0F) << 16) | (uint32_t)data[4] << 8 | data[5];

    *humidity = (raw_humidity / 1048576.0f) * 100.0f;
    *temprature = (raw_temprature / 1048576.0f) * 200.0f - 50.0f;
    printf("[AHT20] raw: %02X %02X %02X %02X %02X %02X\n",
           data[0], data[1], data[2], data[3], data[4], data[5]);
    return true;
}
