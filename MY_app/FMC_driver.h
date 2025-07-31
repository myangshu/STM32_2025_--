#ifndef FMC_Driver__
#define FMC_Driver__
#include "stm32f429_winner.h"
#include <stdio.h>
#include <stdint.h>
#include <math.h>
#include "string.h"
#include "fmc.h"
#define PI 3.14159265358979323846
#define POINTS 4096			// 一个周期的采样点数
#define MAX_AMPLITUDE 16383 // 14位最大值 (2^14 - 1)

#define DDS_FS 200000000
#define DDS_PHASE_WIDTHE 32

// 全局波形查找表（每种波形4096点）
extern __IO uint16_t wave_table[4][POINTS]; // [SINE, SQUARE, TRIANGLE, SAWTOOTH]
extern __IO uint16_t adc_buffer_a[4096];
extern __IO uint16_t adc_buffer_b[4096];

// 波形类型枚举
typedef enum
{
	SINE,	  // 正弦波
	SQUARE,	  // 方波
	TRIANGLE, // 三角波
	SAWTOOTH  // 锯齿波
} WaveformType;

uint32_t calculate_dds_fcw(double f_out, double f_clk, int n_bits);
uint16_t calculate_freq_deviation_word(double max_freq_deviation);
uint16_t calculate_dds_phase_offset(double phase_deg);
void init_wave_tables(double amplitude_ratio);
void init_wave_tables_sin(double amplitude_ratio);
uint16_t get_wave_value(uint32_t index, WaveformType type);
void send_SW_data(WaveformType type);
void send_Freq1_data(double SW_Freq, double SW_Phase);
void send_Freq2_data(double SW_Freq, double SW_Phase);
void send_CW_data(double CW_Freq, double CW_Phase, WaveformType type);
void AD_get_vel(void);

#endif
