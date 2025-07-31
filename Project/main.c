//-----------------------------------------------------------------
// 程序描述:
// 		 FMC实验
// 作    者: 凌智电子
// 开始日期: 2018-08-04
// 完成日期: 2018-08-04
// 修改日期: 
// 当前版本: V1.0
// 历史版本:
//  - V1.0: (2018-08-04)	FMC的读写
// 调试工具: 凌智STM32F429+Cyclone IV电子系统设计开发板、LZE_ST_LINK2
// 说    明: 通过按下按键K1，发送数据给FPGA并从FPGA中读取出来！！
//    
//-----------------------------------------------------------------

//-----------------------------------------------------------------
// 头文件包含
//-----------------------------------------------------------------


#include "main.h"

//-----------------------------------------------------------------
u8 Flag,Flag1;
u16 value;
u16 data[16];	// 读取数据缓存区
__IO uint16_t adc_buffer_a[4096];
__IO uint16_t adc_buffer_b[4096];
//-----------------------------------------------------------------
// 主程序
//-----------------------------------------------------------------

#include <stdio.h>
#include <stdint.h>
#include <math.h>

u32 DDS_1_freq  = 0;
u32 DDS_2_freq  = 0;
u16 DDS_1_phase = 0;
u16 DDS_2_phase = 0;
u32 FSK_Freq_0 = 0;
u32 FSK_Freq_1 = 0;
u16 sin_wave[4096];



FFT_main_struct FFT_struct;


// void Set_FM_Mode(double 
int main(void)
{ 
	HAL_Init();                     // 初始化HAL库   
	SystemClock_Config(360,25,2,8); // 设置时钟,180Mhz
	uart_init(115200);              // 初始化USART
	LED_Init();                     // 初始化LED 
	KEY_Init();                     // 初始化按键
	SDRAM_Init();                	// SDRAM初始化
	MX_FMC_Init();					// 初始化FMC
	init_wave_tables(0.157480);
	send_SW_data(SINE);  //通道1
	FFT_init(	&FFT_struct,
				81920.0f,
				2048,
				0,
				type_hamming
	);
	printf("sys up\n");
//	send_CW_data(10000, 0, SQUARE);	//通道2
//	send_Freq1_data(50000, 0);

	freq_test();
	
	
	// float32_t f_target = 1000.0f; // 目标频率
	// float32_t A_desired = 1.0f;   // 希望的输出
	// dac_amplitude_set(f_target, A_desired);
	// passby_output_set();
	while(1)
	{
		
	}


}
//-----------------------------------------------------------------
// End Of File
//-----------------------------------------------------------------
