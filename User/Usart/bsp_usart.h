#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/*
 * USART1 串口驱动（STM32F103 标准库）
 *   115200 - 8 数据位 - N 无校验 - 1 停止位
 *   PA9 = TX，PA10 = RX，RXNE 接收中断：收到字符先存入缓冲区，
 *   主循环每隔 USART1_ECHO_INTERVAL_MS 只回显一个字符，
 *   效果 = 发送框打 123 一次发出，接收区依次出现 1、2、3（一次只上传一个字符）。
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

/* 每 500ms 只从缓冲区回显一个字符；想快一点改小这个值，如 200U */
#define USART1_ECHO_INTERVAL_MS  500U
/* 接收缓冲区大小（一次发进来的字符先存这里排队） */
#define USART1_RX_BUF_SIZE       64U

/* FreeRTOS：中断里调用 FromISR API，抢占优先级数值必须 >= 5 */
#define USART1_PRE_PRIORITY      5U
#define USART1_SUB_PRIORITY      0U

void USART1_Config(void);
void USART1_SendByte(uint8_t data);
void USART1_SendString(const char *str);

/* 接收缓冲区：中断里存，主循环里按节奏一个一个取 */
void     USART1_RxBufPush(uint8_t data);       /* 中断调用：存一个收到的字符 */
uint8_t  USART1_RxBufPop(uint8_t *pData);      /* 主循环调用：取一个字符，返回 1=取到 */
uint16_t USART1_RxBufCount(void);              /* 缓冲区里还有几个待回显 */

/* 中断服务函数用（stm32f10x_it.c） */
uint8_t USART1_ReceiveByte(void);              /* 读数据寄存器，同时清 RXNE */
uint8_t USART1_RxIrqStatus(void);              /* RXNE 是否置位 */
void    USART1_ClearRxIrq(void);               /* 清 RXNE 标志 */

#endif /* __BSP_USART_H */
