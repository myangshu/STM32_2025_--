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
// 宏定义
//-----------------------------------------------------------------
// 标准频率校正 
// 输入1MHz 方波信号, 得到对应的测量值 F1
// 根据根据 1M/F1 = Fs/90M  推算出实际的Fs
// Fs=1M / F1 * 90M 

#define				FRE_IN					1000000					// 待测信号输入频率值
// 校正时先将FRE_TEST设置与输入信号频率一致 
#define				FRE_TEST				1000021					// 实际测量值  (取整)

#define				STANDERD_TIM_CLK   ((float)FRE_IN / FRE_TEST * 90000000)

//-----------------------------------------------------------------
// 全局变量
//-----------------------------------------------------------------
u16 TIM2_IT_CNT = 0;            // TIM2 中断次数计数
u16 TIM3_IT_CNT = 0;            // TIM3 中断次数计数

u16 TIM2_CNT = 0;								// TIM2计数器中计数值
u16 TIM3_CNT = 0;								// TIM3计数器中计数值

u8  Mstatus = MEASU_END;        // 测量状态：结束状态
	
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
	u32 Standard_Count = 0;					// 闸门时间内标准信号的计数值
  u32 Measured_Count = 0;					// 闸门时间内待测信号的计数值
					// 待测信号频率
	  float Frequency = 0;
	HAL_Init();                     // 初始化HAL库   
	SystemClock_Config(360,25,2,8); // 设置时钟,180Mhz
	uart_init(115200);              // 初始化USART
	AD9833_Init();
	LED_Init();                     // 初始化LED 
	KEY_Init();                     // 初始化按键
	SDRAM_Init();                	// SDRAM初始化
	MX_FMC_Init();					// 初始化FMC
	init_wave_tables(0.157480);
	send_SW_data(SINE);  //通道1
	 send_Freq1_data(10000, 0);
	FFT_init(	&FFT_struct,
				81920.0f,
				2048,
				0,
				type_hamming
	);

	test_out_init();//初始化测试扫频数据

	AD9833_Set_Phase(AD9833_Out_Sinus, (uint32_t)(10.73742 * 81920), 0,  0);
	AD9833_Set_Frequency(AD9833_CH2, AD9833_Out_Sinus,(uint32_t)(10.73742 * 81920));
	printf("sys up\n");
	TIM2_Init(0xFFFF,0);					// 初始化定时器2
	TIM3_Init(0xFFFF,0);			 		// 初始化定时器3
	
	Mstatus = MEASU_START;          // 测量状态：开始状态
  
  HAL_TIM_IC_Start_IT( &TIM2_Handler, TIM_CHANNEL_1 ); // 启动定时器2  捕捉输入信号上升沿
  HAL_TIM_Base_Start_IT ( &TIM3_Handler );             // 启动定时器3  标准信号计数
//	send_CW_data(10000, 0, SQUARE);	//通道2
//	send_Freq1_data(50000, 0);
	freq_test();
	Filter_identification();
//	AD9833_Set_Phase(AD9833_Out_Sinus, (uint32_t)(10.73742 * 819200), 0,  0);
//	AD9833_Set_Frequency(AD9833_CH2, AD9833_Out_Sinus,(uint32_t)(10.73742 * 819200));
	// float32_t f_target = 1000.0f; // 目标频率
	// float32_t A_desired = 1.0f;   // 希望的输出
	// dac_amplitude_set(f_target, A_desired);
	// passby_output_set();
	float32_t freq = 76800.0f;
	while(1)
	{
	// if ( Mstatus == MEASU_END )
    // {
	// 		HAL_TIM_Base_Start_IT(&TIM3_Handler);                  // 启动定时器3  用于超时检测
    //   // 获取标准计数值
    //   Standard_Count = ( TIM3_IT_CNT << 16) + TIM3_CNT;
    //   // 获取待测计数值
    //   Measured_Count = ( TIM2_IT_CNT << 16) + TIM2_CNT;
      
    //   if ( Standard_Count == 0 )
    //     Frequency = 0;
    //   else 
    //     Frequency = (float)Measured_Count * STANDERD_TIM_CLK / Standard_Count;
			
	//  Mstatus = MEASU_START;   // 测量状态：开始测量
      
    //   HAL_TIM_OC_Start_IT ( &TIM2_Handler, TIM_CHANNEL_1 );  // 启动下一轮测量
	//   }
		AD9833_Set_Phase(AD9833_Out_Sinus, (uint32_t)(10.73742 * freq), 0,  0);
		AD9833_Set_Frequency(AD9833_CH2, AD9833_Out_Sinus,(uint32_t)(10.73742 * freq));
		passby_output_set();
	}
}
//-----------------------------------------------------------------
// End Of File
//-----------------------------------------------------------------
