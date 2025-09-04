//-----------------------------------------------------------------
// 程序描述:
// 		 串口通讯驱动程序
// 作    者: 凌智电子
// 开始日期: 2018-08-04
// 完成日期: 2018-08-04
// 修改日期:
// 当前版本: V1.0
// 历史版本:
//  - V1.0: (2018-08-04)串口初始化，串口中断
// 调试工具: 凌智STM32F429+Cyclone IV电子系统设计开发板、LZE_ST_LINK2
// 说    明:
//
//-----------------------------------------------------------------

//-----------------------------------------------------------------
// 头文件包含
//-----------------------------------------------------------------
#include "usart.h"
#include "delay.h"
#include "string.h"
#include "arm_math.h"
//-----------------------------------------------------------------
__IO uint8_t system_state = SYSTEM_FREE;
u8 USART_RX_BUF[USART_REC_LEN];	 // 接收缓冲,最大USART_REC_LEN个字节.
u16 USART_RX_STA = 0;			 // 接收状态标记（bit15：接收完成标志  bit14：接收到0x0d   bit13~0：接收到的有效字节数目）
u8 aRxBuffer[RXBUFFERSIZE];		 // HAL库使用的串口接收缓冲
UART_HandleTypeDef UART_Handler; // UART句柄
__IO uint8_t uart_receive_buffer[256];
__IO uint8_t uart_receive_bufferprocess[256];
UART_HandleTypeDef huart2;

__IO uint8_t data_len;
DMA_HandleTypeDef hdma_usart2_rx;
extern __IO uint8_t lockphase;

void process_received_data()
{
	if (data_len)
	{
		float32_t freq_set = 0;
		float32_t VPP_mV = 0;
		switch (uart_receive_bufferprocess[0])
		{
		case 0x45: // 启动频率幅值设定
			lockphase = 0;
			freq_set = uart_receive_bufferprocess[2] + (uart_receive_bufferprocess[3] << 8) + (uart_receive_bufferprocess[4] << 16) + (uart_receive_bufferprocess[5] << 24);
			VPP_mV = uart_receive_bufferprocess[6] + (uart_receive_bufferprocess[7] << 8) + (uart_receive_bufferprocess[8] << 16) + (uart_receive_bufferprocess[9] << 24);
			if (uart_receive_bufferprocess[1] == 0x61)
			{
				dac_amplitude_set(freq_set, VPP_mV / 1000.0f, 0); // 设置DAC输出幅值
			}
			else
			{
				dac_amplitude_set(freq_set, VPP_mV / 1000.0f, 1);
			}

			break;
		case 0x50: // 启动扫频
			if (system_state == SYSTEM_FREE)
			{
				uint8_t chaar[30] = {0};
				sprintf((char *)chaar, "page1.t7.txt=\"学习中\"");
				chaar[21] = 0xff;
				chaar[22] = 0xff;
				chaar[23] = 0xff;
				HAL_UART_Transmit(&huart2, chaar, 24, 1000);
				sprintf((char *)chaar, "page2.t7.txt=\"学习中\"");
				chaar[21] = 0xff;
				chaar[22] = 0xff;
				chaar[23] = 0xff;
				HAL_UART_Transmit(&huart2, chaar, 24, 1000);
				// printf("page1.t7.txt=\"学习中\"");
				// printf("page2.t7.txt=\"学习中\"");
				freq_scan_test();
				Filter_identification();
				// printf("page1.t7.txt=\"学习完成\"");
				// printf("page2.t7.txt=\"学习完成\"");
				sprintf((char *)chaar, "page1.t7.txt=\"学习完成\"");
				chaar[23] = 0xff;
				chaar[24] = 0xff;
				chaar[25] = 0xff;
				HAL_UART_Transmit(&huart2, chaar, 26, 1000);
				sprintf((char *)chaar, "page2.t7.txt=\"学习完成\"");
				chaar[23] = 0xff;
				chaar[24] = 0xff;
				chaar[25] = 0xff;
				HAL_UART_Transmit(&huart2, chaar, 26, 1000);
			}
			break;
		case 0x49: // 启动锁相输出
			passby_output_set();
			break;
		case 0x55: // 启动幅频特性显示
			break;
		case 0x56: // 启动幅频特性显示
			break;
		default:
			break;
		}
		memset((void *)uart_receive_bufferprocess, 0, sizeof(uart_receive_bufferprocess)); // 清空接收缓冲
		data_len = 0;
	}
}
// SYSTEM_FREE,
// SYSTEM_SCANFREQ,
// SYSTEM_OUTPUT_DIRECT,
// SYSTEM_OUTPUT_OVERFILTER,
// SYSTEM_OUTPUT_COLLECT,
//-----------------------------------------------------------------
// void uart_init(u32 bound)
//-----------------------------------------------------------------
//
// 函数功能: 串口1初始化
// 入口参数: u32 bound：波特率
// 返回参数: 无
// 注意事项: 无
//
//-----------------------------------------------------------------
void uart_init(u32 bound)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	// UART 初始化设置
	UART_Handler.Instance = USARTx;					   // USART1
	UART_Handler.Init.BaudRate = bound;				   // 波特率
	UART_Handler.Init.WordLength = UART_WORDLENGTH_8B; // 字长为8位数据格式
	UART_Handler.Init.StopBits = UART_STOPBITS_1;	   // 一个停止位
	UART_Handler.Init.Parity = UART_PARITY_NONE;	   // 无奇偶校验位
	UART_Handler.Init.HwFlowCtl = UART_HWCONTROL_NONE; // 无硬件流控
	UART_Handler.Init.Mode = UART_MODE_TX_RX;		   // 收发模式
	HAL_UART_Init(&UART_Handler);					   // HAL_UART_Init()会使能UART1

	// 该函数会开启接收中断：标志位UART_IT_RXNE，并且设置接收缓冲以及接收缓冲接收最大数据量
	HAL_UART_Receive_IT(&UART_Handler, (u8 *)aRxBuffer, RXBUFFERSIZE);
	__HAL_DMA_DISABLE_IT(&hdma_usart2_rx, DMA_IT_HT);
	__HAL_RCC_DMA1_CLK_ENABLE();
	GPIO_InitStruct.Pin = GPIO_PIN_2 | GPIO_PIN_3;
	GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
	GPIO_InitStruct.Pull = GPIO_NOPULL;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
	GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
	HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
	hdma_usart2_rx.Instance = DMA1_Stream5;
	hdma_usart2_rx.Init.Channel = DMA_CHANNEL_4;
	hdma_usart2_rx.Init.Direction = DMA_PERIPH_TO_MEMORY;
	hdma_usart2_rx.Init.PeriphInc = DMA_PINC_DISABLE;
	hdma_usart2_rx.Init.MemInc = DMA_MINC_ENABLE;
	hdma_usart2_rx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
	hdma_usart2_rx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
	hdma_usart2_rx.Init.Mode = DMA_CIRCULAR;
	hdma_usart2_rx.Init.Priority = DMA_PRIORITY_LOW;
	hdma_usart2_rx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
	if (HAL_DMA_Init(&hdma_usart2_rx) != HAL_OK)
	{
		while (1)
			;
	}
	__HAL_LINKDMA(&huart2, hdmarx, hdma_usart2_rx);

	__HAL_RCC_USART2_CLK_ENABLE();
	__HAL_RCC_GPIOA_CLK_ENABLE();

	huart2.Instance = USART2;
	huart2.Init.BaudRate = 115200;
	huart2.Init.WordLength = UART_WORDLENGTH_8B;
	huart2.Init.StopBits = UART_STOPBITS_1;
	huart2.Init.Parity = UART_PARITY_NONE;
	huart2.Init.Mode = UART_MODE_TX_RX;
	huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
	huart2.Init.OverSampling = UART_OVERSAMPLING_16;
	if (HAL_UART_Init(&huart2) != HAL_OK)
	{
		while (1)
			;
	}

	__HAL_UART_ENABLE_IT(&huart2, UART_IT_IDLE);
	HAL_NVIC_SetPriority(USART2_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(USART2_IRQn);
	HAL_UART_Receive_DMA(&huart2, (uint8_t *)uart_receive_buffer, 256);
	HAL_NVIC_SetPriority(DMA1_Stream5_IRQn, 0, 0);
	HAL_NVIC_EnableIRQ(DMA1_Stream5_IRQn);
}

// void MY_UART_IRQHandler_Callback(UART_HandleTypeDef *uartHandle)
// {
// 	HAL_UART_DMAStop(&huart2);
// 	data_len = 256 - __HAL_DMA_GET_COUNTER(&hdma_usart2_rx);
// 	if (data_len > 0)
// 	{
// 		// process_received_data(); // 解析有效数据
// 	}

// 	// memset(uart_receive_buffer,0,data_len);
// 	// data_len = 0;

// 	HAL_UART_Receive_DMA(&huart2, (uint8_t *)uart_receive_buffer, 256);
// 	// if(uart_receive_bu
// }

// void MY_UART_IRQHandler(UART_HandleTypeDef *uartHandle)
// {
// 	if (uartHandle->Instance == USART2)
// 	{
// 		if (__HAL_UART_GET_FLAG(&huart2, UART_FLAG_IDLE) != RESET)
// 		{
// 			__HAL_UART_CLEAR_IDLEFLAG(&huart2);
// 			MY_UART_IRQHandler_Callback(&huart2);
// 		}
// 	}
// }

//-----------------------------------------------------------------
// void HAL_UART_MspInit(UART_HandleTypeDef *huart)
//-----------------------------------------------------------------
//
// 函数功能: UART底层初始化，时钟使能，引脚配置，中断配置
// 入口参数: huart:串口句柄
// 返回参数: 无
// 注意事项: 此函数会被HAL_UART_Init()调用
//
//-----------------------------------------------------------------
void HAL_UART_MspInit(UART_HandleTypeDef *huart)
{
	GPIO_InitTypeDef GPIO_Initure;

	if (huart->Instance == USARTx) // 如果是串口1，进行串口1 MSP初始化
	{
		USART_RX_GPIO_CLK_ENABLE();
		USART_TX_GPIO_CLK_ENABLE();
		USART_CLK_ENABLE(); // 使能USART1时钟

		GPIO_Initure.Pin = USART_TX_PIN;				  // PA9 -> USART1_TX
		GPIO_Initure.Mode = GPIO_MODE_AF_PP;			  // 复用推挽输出
		GPIO_Initure.Pull = GPIO_PULLUP;				  // 上拉
		GPIO_Initure.Speed = GPIO_SPEED_FAST;			  // 高速
		GPIO_Initure.Alternate = USART_TX_AF;			  // 复用为USART1
		HAL_GPIO_Init(USART_TX_GPIO_PORT, &GPIO_Initure); // 初始化PA9

		GPIO_Initure.Pin = USART_RX_PIN;				  // PA10 -> USART1_RX
		HAL_GPIO_Init(USART_RX_GPIO_PORT, &GPIO_Initure); // 初始化PA10

		HAL_NVIC_EnableIRQ(USART_IRQn);			// 使能USART1中断通道
		HAL_NVIC_SetPriority(USART_IRQn, 3, 3); // 抢占优先级3，子优先级3
	}
}

//-----------------------------------------------------------------
// void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
//-----------------------------------------------------------------
//
// 函数功能: 串口中断回调函数
// 入口参数: huart:串口句柄
// 返回参数: 无
// 注意事项: 无
//
//-----------------------------------------------------------------
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if (huart->Instance == USARTx) // 如果是串口1
	{
		if ((USART_RX_STA & 0x8000) == 0) // 接收未完成
		{
			if (USART_RX_STA & 0x4000) // 接收到了0x0d
			{
				if (aRxBuffer[0] != 0x0a) // 接收错误,重新开始
					USART_RX_STA = 0;
				else // 接收完成了
					USART_RX_STA |= 0x8000;
			}
			else // 还没收到0X0D
			{
				if (aRxBuffer[0] == 0x0d)
					USART_RX_STA |= 0x4000;
				else
				{
					USART_RX_BUF[USART_RX_STA & 0X3FFF] = aRxBuffer[0];
					USART_RX_STA++;
					if (USART_RX_STA > (USART_REC_LEN - 1))
						USART_RX_STA = 0; // 接收数据错误,重新开始接收
				}
			}
		}
	}
}

//-----------------------------------------------------------------
// void USART1_IRQHandler(void)
//-----------------------------------------------------------------
//
// 函数功能: 串口1中断服务程序
// 入口参数: 无
// 返回参数: 无
// 注意事项: 无
//
//-----------------------------------------------------------------
void USART1_IRQHandler(void)
{
	u32 timeout = 0;
	u32 maxDelay = 0x1FFFF;

	HAL_UART_IRQHandler(&UART_Handler); // 调用HAL库中断处理公用函数

	timeout = 0;
	while (HAL_UART_GetState(&UART_Handler) != HAL_UART_STATE_READY) // 等待就绪
	{
		timeout++; // 超时处理
		if (timeout > maxDelay)
			break;
	}

	timeout = 0;
	// 一次处理完成之后，重新开启中断并设置RxXferCount为1
	while (HAL_UART_Receive_IT(&UART_Handler, (u8 *)aRxBuffer, RXBUFFERSIZE) != HAL_OK)
	{
		timeout++; // 超时处理
		if (timeout > maxDelay)
			break;
	}
}

//-----------------------------------------------------------------
// void USART1_Puts_NUM(char *str, u16 N)
//-----------------------------------------------------------------
//
// 函数功能: 串口1中断服务程序
// 入口参数: char *str：要传送的数据指针
//					 u16 N：传送的个数
// 返回参数: 无
// 注意事项: 无
//
//-----------------------------------------------------------------
void USART1_Puts_NUM(char *str, u16 N)
{
	delay_us(1);
	HAL_UART_Transmit(&UART_Handler, (uint8_t *)str, N, 0xff);
	delay_us(1);
}

//-----------------------------------------------------------------
// 加入以下代码,支持printf函数
//-----------------------------------------------------------------
#if 1
#pragma import(__use_no_semihosting)
// 标准库需要的支持函数
struct __FILE
{
	int handle;
};
FILE __stdout;

// 定义_sys_exit()以避免使用半主机模式
void _sys_exit(int x)
{
	x = x;
}

// 重定义fputc函数
int fputc(int ch, FILE *f)
{
	while ((USART1->SR & 0X40) == 0)
		; // 循环发送,直到发送完毕
	USART1->DR = (u8)ch;
	return ch;
}
#endif

//-----------------------------------------------------------------
// End Of File
//-----------------------------------------------------------------
