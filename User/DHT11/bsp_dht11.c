#include "bsp_dht11.h"
#include "bsp_systick.h"    /* Delay_ms */

/*
 * 单总线底层：PE6 在「输出(推挽)」与「输入(浮空/上拉)」之间切换。
 * 板上已有 2.7K 上拉到 3.3V，释放总线靠上拉回到高电平。
 */
#define DHT11_DATA_OUT()  { GPIO_InitTypeDef g; g.GPIO_Pin = DHT11_GPIO_PIN; \
                            g.GPIO_Mode = GPIO_Mode_Out_PP; g.GPIO_Speed = GPIO_Speed_50MHz; \
                            GPIO_Init(DHT11_GPIO_PORT, &g); }
#define DHT11_DATA_IN()   { GPIO_InitTypeDef g; g.GPIO_Pin = DHT11_GPIO_PIN; \
                            g.GPIO_Mode = GPIO_Mode_IN_FLOATING; g.GPIO_Speed = GPIO_Speed_50MHz; \
                            GPIO_Init(DHT11_GPIO_PORT, &g); }

#define DHT11_DATA_HIGH() GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_DATA_LOW()  GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN)
#define DHT11_DATA_READ() GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN)

/* 调试用：最近一次读取的 5 个原始字节 */
uint8_t g_dht11_raw[5] = {0U, 0U, 0U, 0U, 0U};

/*---------------- us 延时：用 DWT 周期计数器（Cortex-M3 通用，72MHz 下 1us=72 cycles） ----------------*/
/* 本工程自带的老版 CMSIS(core_cm3.h) 没有 DWT 结构体定义，这里按 ARMv7-M 手册自行定义 */
typedef struct
{
    __IO uint32_t CTRL;      /* 0x00 */
    __IO uint32_t CYCCNT;    /* 0x04 */
} DHT11_DWT_TypeDef;
#define DHT11_DWT   ((DHT11_DWT_TypeDef *)0xE0001000UL)

static void DHT11_Delay_us_Init(void)
{
    /* 使能 DWT：DEMCR.TRCENA=1，清零 CYCCNT，使能 CYCCNTENA */
    CoreDebug->DEMCR |= (uint32_t)(1UL << 24);
    DHT11_DWT->CYCCNT = 0UL;
    DHT11_DWT->CTRL  |= (uint32_t)(1UL << 0);
}

static void DHT11_Delay_us(uint32_t us)
{
    uint32_t start = DHT11_DWT->CYCCNT;
    uint32_t ticks = us * (SystemCoreClock / 1000000UL);   /* 每 us 的系统时钟周期数 */
    while ((DHT11_DWT->CYCCNT - start) < ticks)
    {
    }
}

/**
  * @brief  初始化 DHT11 数据线 GPIO（PE6），释放总线（输入高电平）
  */
void DHT11_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);

    /* 先配置为推挽输出并输出高（释放状态），之后在读写时动态切换方向 */
    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
    DHT11_DATA_HIGH();

    DHT11_Delay_us_Init();
}

/**
  * @brief  读一个字节（高位先传）
  */
static uint8_t DHT11_ReadByte(void)
{
    uint8_t i, byte = 0U;
    uint32_t timeout;

    for (i = 0U; i < 8U; i++)
    {
        /* 1) 等上一个 bit 的高电平结束，总线变低（新 bit 的 50us 低电平开始） */
        timeout = 200000UL;
        while ((DHT11_DATA_READ() != 0U) && (timeout-- != 0U))
        {
        }
        /* 2) 等低电平结束，总线变高 */
        timeout = 200000UL;
        while ((DHT11_DATA_READ() == 0U) && (timeout-- != 0U))
        {
        }
        /* 3) 高电平开始 30us 后采样：
         *    数据 0：高电平约 24us，此时已变低 -> 读到 0
         *    数据 1：高电平约 70us，此时仍为高 -> 读到 1 */
        DHT11_Delay_us(30U);
        byte <<= 1;
        if (DHT11_DATA_READ() != 0U)
        {
            byte |= 0x01U;
        }
    }
    return byte;
}

/**
  * @brief  读取一次温湿度
  * @param  pData: 存放解析后的温湿度
  * @retval DHT11_OK 成功；DHT11_ERR_NO_RESPONSE 无响应；DHT11_ERR_CHECKSUM 校验错误
  */
uint8_t DHT11_Read(DHT11_Data_TypeDef *pData)
{
    uint8_t buf[5] = {0U};
    uint8_t i;
    uint32_t timeout;

    if (pData == 0)
    {
        return DHT11_ERR_NO_RESPONSE;
    }

    /* --- 主机发起始信号：拉低 20ms（规格 18~30ms） --- */
    DHT11_DATA_OUT();
    DHT11_DATA_LOW();
    Delay_ms(20U);
    DHT11_DATA_HIGH();

    /* --- 切换为输入，等待传感器响应 --- */
    DHT11_DATA_IN();

    /* 等传感器把总线拉低（响应低电平 83us） */
    timeout = 100000UL;
    while ((DHT11_DATA_READ() != 0U) && (timeout-- != 0U))
    {
    }
    if (timeout == 0U)
    {
        return DHT11_ERR_NO_RESPONSE;
    }

    /* 等响应低电平结束，变高（约 83us） */
    timeout = 100000UL;
    while ((DHT11_DATA_READ() == 0U) && (timeout-- != 0U))
    {
    }
    if (timeout == 0U)
    {
        return DHT11_ERR_NO_RESPONSE;
    }

    /* 等响应高电平结束，变低（约 87us），随后进入 40bit 数据 */
    timeout = 100000UL;
    while ((DHT11_DATA_READ() != 0U) && (timeout-- != 0U))
    {
    }
    if (timeout == 0U)
    {
        return DHT11_ERR_NO_RESPONSE;
    }

    /* --- 读 5 字节 = 40bit --- */
    for (i = 0U; i < 5U; i++)
    {
        buf[i] = DHT11_ReadByte();
        g_dht11_raw[i] = buf[i];       /* 调试：保存原始字节 */
    }

    /* --- 校验和：前 4 字节相加取低 8 位应等于第 5 字节 --- */
    if (((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3])) != buf[4])
    {
        return DHT11_ERR_CHECKSUM;
    }

    pData->humi_int = buf[0];
    pData->humi_dec = buf[1];
    pData->temp_int = buf[2];
    pData->temp_dec = buf[3];

    return DHT11_OK;
}
