#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/*
 * USART1 串口驱动（STM32F103 标准库）
 *   115200 - 8 数据位 - N 无校验 - 1 停止位
 *   PA9 = TX，PA10 = RX，RXNE 接收中断：收到一个字符就原样回显。
 *
 * 【按原理图修改点 1：串口引脚】
 *   野火指南者板载 CH340 / 蓝牙模块均接 USART1：PA9(TX)、PA10(RX)。
 *   若你的串口模块接的是 USART2/3，改下面 PORT/PIN/CLK 及 IRQ 通道即可。
 */
#define USART1_CLK               RCC_APB2Periph_USART1

#define USART1_TX_GPIO_CLK       RCC_APB2Periph_GPIOA
#define USART1_TX_GPIO_PORT      GPIOA
#define USART1_TX_GPIO_PIN       GPIO_Pin_9     /* PA9 = USART1_TX */

#define USART1_RX_GPIO_CLK       RCC_APB2Periph_GPIOA
#define USART1_RX_GPIO_PORT      GPIOA
#define USART1_RX_GPIO_PIN       GPIO_Pin_10    /* PA10 = USART1_RX */

#define USART1_BAUDRATE          115200U

/* 【按原理图修改点 2：中断优先级】分组为 2 位抢占 + 2 位子优先级 */
#define USART1_PRE_PRIORITY      1U
#define USART1_SUB_PRIORITY      1U

void USART1_Config(void);
void USART1_SendByte(uint8_t data);
void USART1_SendString(const char *str);

#endif /* __BSP_USART_H */
