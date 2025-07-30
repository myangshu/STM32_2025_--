//-----------------------------------------------------------------
// 程序描述:
//     FMC驱动程序
// 作    者: 凌智电子
// 开始日期: 2018-08-04
// 完成日期: 2018-08-04
// 修改日期: 
// 当前版本: V1.0
// 历史版本:
//  - V1.0: (2018-08-04)	FMC的初始化和配置
// 调试工具: 凌智STM32F429+CycloneIV电子系统设计开发板、LZE_ST_LINK2
// 说    明: 
//    
//-----------------------------------------------------------------

//-----------------------------------------------------------------
// 头文件包含
//-----------------------------------------------------------------
#include "fmc.h"
#include "delay.h"
//-----------------------------------------------------------------

SRAM_HandleTypeDef hsram1;	

//-----------------------------------------------------------------
// void MX_FMC_Init(void)
//-----------------------------------------------------------------
// 
// 函数功能: FMC初始化
// 入口参数: 无 
// 返 回 值: 无
// 注意事项: 无
//
//-----------------------------------------------------------------
void MX_FMC_Init(void)
{
  FMC_NORSRAM_TimingTypeDef FSMC_ReadWriteTim;

  hsram1.Instance = FMC_NORSRAM_DEVICE;
  hsram1.Extended = FMC_NORSRAM_EXTENDED_DEVICE;
  hsram1.Init.NSBank = FMC_NORSRAM_BANK2;													// 使用NE2
  hsram1.Init.DataAddressMux = FMC_DATA_ADDRESS_MUX_ENABLE;				// 地址/数据线复用
  hsram1.Init.MemoryType = FMC_MEMORY_TYPE_PSRAM;									// PSRAM
  hsram1.Init.MemoryDataWidth = FMC_NORSRAM_MEM_BUS_WIDTH_16;			// 16位数据宽度
  hsram1.Init.BurstAccessMode = FMC_BURST_ACCESS_MODE_DISABLE;		// 是否使能突发访问,仅对同步突发存储器有效,此处未用到
  hsram1.Init.WaitSignalPolarity = FMC_WAIT_SIGNAL_POLARITY_LOW;	// 等待信号的极性,仅在突发模式访问下有用
  hsram1.Init.WrapMode = FMC_WRAP_MODE_DISABLE;
  hsram1.Init.WaitSignalActive = FMC_WAIT_TIMING_BEFORE_WS;				// 存储器是在等待周期之前的一个时钟周期还是等待周期期间使能NWAIT
  hsram1.Init.WriteOperation = FMC_WRITE_OPERATION_ENABLE;				// 存储器写使能
  hsram1.Init.WaitSignal = FMC_WAIT_SIGNAL_DISABLE;								// 等待使能位,此处未用到
  hsram1.Init.ExtendedMode = FMC_EXTENDED_MODE_DISABLE;						// 是否使能扩展模式
  hsram1.Init.AsynchronousWait = FMC_ASYNCHRONOUS_WAIT_DISABLE;		// 是否使能同步传输模式下的等待信号,此处未用到
  hsram1.Init.WriteBurst = FMC_WRITE_BURST_DISABLE;								// 禁止突发写
  hsram1.Init.ContinuousClock = FMC_CONTINUOUS_CLOCK_SYNC_ONLY;
  hsram1.Init.PageSize = FMC_PAGE_SIZE_NONE;
	
  // FSMC读写时序控制寄存器
	FSMC_ReadWriteTim.AddressSetupTime=3;        		// 地址建立时间(ADDSET)为0个HCLK
	FSMC_ReadWriteTim.AddressHoldTime=0;
	FSMC_ReadWriteTim.DataSetupTime=6;           		// 数据保存时间(DATAST)为5个HCLK
	HAL_FMC_MspInit();															// 函数功能: FMC底层驱动，引脚配置，时钟使能
	HAL_SRAM_Init(&hsram1,&FSMC_ReadWriteTim,NULL);		
	delay_ms(50); 
}

static uint32_t FMC_Initialized = 0;	// FMC开启初始化标志位

//-----------------------------------------------------------------
// static void HAL_FMC_MspInit(void)
//-----------------------------------------------------------------
// 
// 函数功能: FMC底层驱动，引脚配置，时钟使能
// 入口参数: 无 
// 返 回 值: 无
// 注意事项: 此函数会被HAL_SDRAM_Init()调用
//  PE7    ------> FMC_DA4
//  PE8    ------> FMC_DA5
//  PE9    ------> FMC_DA6
//  PE10   ------> FMC_DA7
//  PE11   ------> FMC_DA8
//  PE12   ------> FMC_DA9
//  PE13   ------> FMC_DA10
//  PE14   ------> FMC_DA11
//  PE15   ------> FMC_DA12
//  PD8    ------> FMC_DA13
//  PD9    ------> FMC_DA14
//  PD10   ------> FMC_DA15
//  PD14   ------> FMC_DA0
//  PD15   ------> FMC_DA1
//  PD0    ------> FMC_DA2
//  PD1    ------> FMC_DA3
//  PD4    ------> FMC_NOE
//  PD5    ------> FMC_NWE
//  PG9    ------> FMC_NE2
//  PB7    ------> FMC_NL
//
//-----------------------------------------------------------------
void HAL_FMC_MspInit(void)
{
  GPIO_InitTypeDef GPIO_InitStruct;
	
  if (FMC_Initialized) 	
	{
    return;							// FMC已完成初始化，返回
  }
  FMC_Initialized = 1;	// FMC开启初始化标志位置位

  __HAL_RCC_FMC_CLK_ENABLE();			// 开启FMC时钟
	__HAL_RCC_GPIOB_CLK_ENABLE();   // 开启GPIOB时钟
  __HAL_RCC_GPIOD_CLK_ENABLE();   // 开启GPIOD时钟
	__HAL_RCC_GPIOE_CLK_ENABLE();   // 开启GPIOE时钟
	__HAL_RCC_GPIOG_CLK_ENABLE();   // 开启GPIOG时钟

	// 初始化PE7 8 9 10 11 12 13 14 15
  GPIO_InitStruct.Pin = GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 |
												GPIO_PIN_11| GPIO_PIN_12| GPIO_PIN_13| GPIO_PIN_14 |
												GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;							// 推挽复用
  GPIO_InitStruct.Pull = GPIO_NOPULL;									// 无上拉下拉
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;	// 高速
  GPIO_InitStruct.Alternate = GPIO_AF12_FMC;					// 复用为FMC
  HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);							// 初始化
	
	// 初始化PD0 1 4 5 8 9 10 11 14 15
	GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5 | 
												GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10| GPIO_PIN_11| 
												GPIO_PIN_14| GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;							// 推挽复用
  GPIO_InitStruct.Pull = GPIO_NOPULL;									// 无上拉下拉
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;	// 高速
  GPIO_InitStruct.Alternate = GPIO_AF12_FMC;					// 复用为FMC
  HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);							// 初始化
	
	// 初始化PG9
  GPIO_InitStruct.Pin = GPIO_PIN_9;										// 初始化PG9
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;							// 推挽复用
  GPIO_InitStruct.Pull = GPIO_NOPULL;									// 无上拉下拉
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;	// 高速
  GPIO_InitStruct.Alternate = GPIO_AF12_FMC;					// 复用为FMC
  HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);							// 初始化

  // 初始化PB7
  GPIO_InitStruct.Pin = GPIO_PIN_7;										// 初始化PB7
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;							// 推挽复用
  GPIO_InitStruct.Pull = GPIO_NOPULL;									// 无上拉下拉
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;	// 高速
  GPIO_InitStruct.Alternate = GPIO_AF12_FMC;					// 复用为FMC
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);							// 初始化
}

static uint32_t FMC_DeInitialized = 0;	// FMC关闭初始化标志位

//-----------------------------------------------------------------
// static void HAL_FMC_MspDeInit(void)
//-----------------------------------------------------------------
// 
// 函数功能: 关闭FMC底层驱动，引脚配置，时钟使能
// 入口参数: 无 
// 返 回 值: 无
// 全局变量: 无
// 注意事项: 此函数会被HAL_SDRAM_Init()调用
//  PE7    ------> FMC_DA4
//  PE8    ------> FMC_DA5
//  PE9    ------> FMC_DA6
//  PE10   ------> FMC_DA7
//  PE11   ------> FMC_DA8
//  PE12   ------> FMC_DA9
//  PE13   ------> FMC_DA10
//  PE14   ------> FMC_DA11
//  PE15   ------> FMC_DA12
//  PD8    ------> FMC_DA13
//  PD9    ------> FMC_DA14
//  PD10   ------> FMC_DA15
//  PD14   ------> FMC_DA0
//  PD15   ------> FMC_DA1
//  PD0    ------> FMC_DA2
//  PD1    ------> FMC_DA3
//  PD4    ------> FMC_NOE
//  PD5    ------> FMC_NWE
//  PG9    ------> FMC_NE2
//  PB7    ------> FMC_NL
//
//-----------------------------------------------------------------
static void HAL_FMC_MspDeInit(void)
{
  if(FMC_DeInitialized) 
	{
    return;	// FMC已关闭初始化，返回
  }
  FMC_DeInitialized = 1;	// FMC关闭初始化标志位置位

  __HAL_RCC_FMC_CLK_DISABLE();	// 关闭FMC时钟
	
	// 关闭初始化PE7 8 9 10 11 12 13 14 15
  HAL_GPIO_DeInit(GPIOE, GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10 |
												 GPIO_PIN_11| GPIO_PIN_12| GPIO_PIN_13| GPIO_PIN_14 |
												 GPIO_PIN_15);
	
	// 关闭初始化PD0 1 4 5 8 9 10 11 14 15
  HAL_GPIO_DeInit(GPIOD, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_4 | GPIO_PIN_5 | 
												 GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10| GPIO_PIN_11| 
												 GPIO_PIN_14| GPIO_PIN_15);
	
	// 关闭初始化PB7
  HAL_GPIO_DeInit(GPIOB, GPIO_PIN_7);
	// 关闭初始化PG9
	HAL_GPIO_DeInit(GPIOG, GPIO_PIN_9);
}

//-----------------------------------------------------------------
// void HAL_SRAM_MspDeInit(SRAM_HandleTypeDef* sramHandle)
//-----------------------------------------------------------------
// 
// 函数功能: 关闭FMC初始化服务函数
// 入口参数: SRAM_HandleTypeDef* sramHandle：句柄
// 返 回 值: 无
// 注意事项: 无
//
//-----------------------------------------------------------------
void HAL_SRAM_MspDeInit(SRAM_HandleTypeDef* sramHandle)
{
  HAL_FMC_MspDeInit();
}

//-----------------------------------------------------------------
// End Of File
//----------------------------------------------------------------- 
