#include "bsp_usart.h"

/*
 * USART1 初始化：TX=PA9 推挽复用，RX=PA10 浮空输入；
 * 115200-8-N-1，使能 RXNE 接收中断。
 * 收到字符不再立刻回显，而是存入下面的环形缓冲区，
 * 由主循环每隔 USART1_ECHO_INTERVAL_MS 取一个回显，实现"一次只上传一个字符"。
 */

/* 接收环形缓冲区（中断写、主循环读，用 volatile） */
static volatile uint8_t  s_rxBuf[USART1_RX_BUF_SIZE];
static volatile uint16_t s_rxHead = 0U;   /* 写位置 */
static volatile uint16_t s_rxTail = 0U;   /* 读位置 */
static volatile uint16_t s_rxCount = 0U;  /* 已有字符数 */

void USART1_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 使能 GPIOA、USART1、AFIO 时钟 */
    RCC_APB2PeriphClockCmd(USART1_TX_GPIO_CLK | USART1_RX_GPIO_CLK | USART1_CLK | RCC_APB2Periph_AFIO, ENABLE);

    /* TX：PA9 推挽复用输出 */
    GPIO_InitStructure.GPIO_Pin   = USART1_TX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(USART1_TX_GPIO_PORT, &GPIO_InitStructure);

    /* RX：PA10 浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = USART1_RX_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(USART1_RX_GPIO_PORT, &GPIO_InitStructure);

    /* USART1：115200-8-N-1，收发双向，无硬件流控 */
    USART_InitStructure.USART_BaudRate            = USART1_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    /* 使能接收中断 */
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    /* NVIC */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = USART1_PRE_PRIORITY;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = USART1_SUB_PRIORITY;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART1, ENABLE);
}

/* 发送单字节（等待发送寄存器空） */
void USART1_SendByte(uint8_t data)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(USART1, data);
}

/* 发送字符串（遇 '\0' 结束） */
void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendByte((uint8_t)*str);
        str++;
    }
}

/* 中断调用：把收到的一个字符存入缓冲区（缓冲区满则丢弃最旧的） */
void USART1_RxBufPush(uint8_t data)
{
    if (s_rxCount >= USART1_RX_BUF_SIZE)
    {
        s_rxTail = (uint16_t)((s_rxTail + 1U) % USART1_RX_BUF_SIZE);
        s_rxCount--;
    }
    s_rxBuf[s_rxHead] = data;
    s_rxHead = (uint16_t)((s_rxHead + 1U) % USART1_RX_BUF_SIZE);
    s_rxCount++;
}

/* 主循环调用：从缓冲区取一个字符；返回 1=取到，0=空 */
uint8_t USART1_RxBufPop(uint8_t *pData)
{
    if ((s_rxCount == 0U) || (pData == 0))
    {
        return 0U;
    }
    *pData = s_rxBuf[s_rxTail];
    s_rxTail = (uint16_t)((s_rxTail + 1U) % USART1_RX_BUF_SIZE);
    s_rxCount--;
    return 1U;
}

/* 还有几个字符等待回显 */
uint16_t USART1_RxBufCount(void)
{
    return s_rxCount;
}

/*
 * USART1 接收中断：读到字符后存缓冲区，回显交给主循环按节奏处理。
 * 函数定义在 stm32f10x_it.c 的 USART1_IRQHandler 中调用。
 */
uint8_t USART1_ReceiveByte(void)
{
    return (uint8_t)USART_ReceiveData(USART1);
}

uint8_t USART1_RxIrqStatus(void)
{
    return (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) ? 1U : 0U;
}

void USART1_ClearRxIrq(void)
{
    USART_ClearITPendingBit(USART1, USART_IT_RXNE);
}
