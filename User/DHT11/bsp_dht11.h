#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/*
 * DHT11 温湿度传感器驱动（STM32F103 标准库）
 *
 * 硬件连接（野火「指南者」原理图确认）：
 *   DHT11/DS18B20 接口：DATA -> PE6，板载 2.7K 上拉（R27），
 *   1=VDD(3.3V) 2=DATA 3=NC 4=GND。单总线双向，空闲为高。
 *
 * 通信时序（奥松电子 DHT11 说明书，2022-12）：
 *   起始：主机拉低 18~30ms，释放后总线由上拉拉高；
 *   响应：传感器拉低 83us + 拉高 87us；
 *   数据：40bit 高位先传 = 湿度整数 + 湿度小数 + 温度整数 + 温度符号/小数 + 校验；
 *         bit0 = 50~58us 低 + 23~27us 高；bit1 = 50~58us 低 + 68~74us 高；
 *   校验：校验字节 = 湿度整数 + 湿度小数 + 温度整数 + 温度小数；
 *   间隔：两次通信至少 2s（本驱动 DHT11_Read 内部不延时，由主循环按 2s 节奏调用）。
 *
 * us 级延时用 Cortex-M3 的 DWT->CYCCNT 周期计数器实现（精确，不占定时器）。
 */

/* 【按原理图修改点】DHT11 数据线引脚 */
#define DHT11_GPIO_CLK            RCC_APB2Periph_GPIOE
#define DHT11_GPIO_PORT           GPIOE
#define DHT11_GPIO_PIN            GPIO_Pin_6      /* PE6 = DHT11/DS18B20 DATA */

/* 读取结果状态码 */
#define DHT11_OK                  0U
#define DHT11_ERR_NO_RESPONSE     1U   /* 无响应（没接传感器 / 时序问题） */
#define DHT11_ERR_CHECKSUM        2U   /* 校验和错误 */

typedef struct
{
    uint8_t humi_int;      /* 湿度整数，如 52 = 52% */
    uint8_t humi_dec;      /* 湿度小数（DHT11 一般为 0） */
    uint8_t temp_int;      /* 温度整数，如 29 = 29℃ */
    uint8_t temp_dec;      /* 温度小数（bit7=1 表示负温） */
} DHT11_Data_TypeDef;

void    DHT11_GPIO_Config(void);
uint8_t DHT11_Read(DHT11_Data_TypeDef *pData);   /* 返回 DHT11_OK / DHT11_ERR_* */

/* 调试用：最近一次读取的 5 个原始字节（湿度整数/小数、温度整数/小数、校验） */
extern uint8_t g_dht11_raw[5];

#endif /* __BSP_DHT11_H */
