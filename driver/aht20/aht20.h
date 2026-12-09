#ifndef __AHT20_H__
#define __AHT20_H__

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief  初始化 AHT20 传感器（检查校准状态，必要时执行软复位/发送初始化指令）
 * @return true: 初始化成功；false: 通信超时或初始化失败
 */
bool aht20_init(void);

/**
 * @brief  发送触发测量命令 (0xAC) 并等待转换完成
 * @return true: 命令发送成功；false: 通信异常
 */
bool aht20_start_measurement(void);

/**
 * @brief  读取 6 字节原始数据并换算为实际温湿度
 * @param  temperature 指向保存温度结果的浮点变量 (单位: ℃)
 * @param  humidity    指向保存湿度结果的浮点变量 (单位: %RH)
 * @return true: 读取与解析成功；false: 通信或读取失败
 */
bool aht20_read_data(float *temprature, float *humidity);

#endif /* __AHT20_H__ */
