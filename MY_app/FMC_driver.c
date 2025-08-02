#include "FMC_driver.h"

__IO uint16_t wave_table[4][POINTS];

/**
 * @brief 计算DDS频率控制字(FCW)
 * @param f_out 期望输出频率(Hz)
 * @param f_clk 参考时钟频率(Hz)，默认为200MHz
 * @param n_bits 相位累加器位数，默认为32
 * @return 32位频率控制字，若参数错误返回0
 */
uint32_t calculate_dds_fcw(double f_out, double f_clk, int n_bits)
{
	// 参数有效性检查
	if (f_out <= 0 || f_out >= f_clk / 2)
	{
		return 0; // 不满足Nyquist采样定理[3,4](@ref)
	}

	const uint64_t max_count = (1ULL << n_bits); // 2^N
	double fcw = (f_out * max_count) / f_clk;	 // FCW = f_out * 2^N / f_clk[4,6](@ref)

	// 边界处理（防止浮点误差）
	if (fcw >= max_count)
		fcw = max_count - 1;
	if (fcw < 0)
		fcw = 0;

	return (uint32_t)round(fcw);
}

/**
 * 计算频偏控制字
 * @param max_freq_deviation 最大频偏值 (Hz)
 * @return 频偏控制字 (32位无符号整数)
 */
uint16_t calculate_freq_deviation_word(double max_freq_deviation)
{
	const uint8_t PHASE_WIDTH = 32;	 // 相位累加器位宽
	const uint8_t INPUT_WIDTH = 14;	 // 输入信号位宽
	const double CLOCK_FREQ = 200e6; // 系统时钟频率 (200MHz)

	// 计算指数部分
	uint8_t exponent = PHASE_WIDTH - INPUT_WIDTH + 1; // 32-14+1=19

	// 计算分母 (2^19)
	double denominator = pow(2.0, exponent); // 524288.0

	// 计算控制字
	uint16_t control_word = (uint16_t)((max_freq_deviation * denominator) / CLOCK_FREQ);

	return control_word;
}
/**
 * @brief 计算DDS相位控制字（ROM地址偏移量）
 * @param phase_deg 期望初始相位（角度制，范围0~360）
 * @return 12位相位控制字（ROM地址偏移量）
 */
uint16_t calculate_dds_phase_offset(double phase_deg)
{
	// 1. 相位归一化到0~360度范围
	phase_deg = fmod(phase_deg, 360.0);
	if (phase_deg < 0)
		phase_deg += 360.0; // 处理负相位

	// 2. 核心计算公式 [2,3](@ref)
	// 公式：POFF = (phase_deg * ROM_SIZE) / 360.0
	const uint16_t ROM_SIZE = 4096; // ROM地址总数（2^12）
	double phase_offset = (phase_deg * ROM_SIZE) / 360.0;

	// 3. 四舍五入取整（因ROM地址必须是整数）
	return (uint16_t)(phase_offset + 0.5);
}

/* 初始化所有波形表（只需调用一次） */
void init_wave_tables(double amplitude_ratio)
{
	if (amplitude_ratio < 0.0)
		amplitude_ratio = 0.0;
	if (amplitude_ratio > 1.0)
		amplitude_ratio = 1.0;

	double offset = (MAX_AMPLITUDE - 1) / 2.0;	 // 8191.5
	double amplitude = offset * amplitude_ratio; // 振幅缩放

	for (int i = 0; i < POINTS; i++)
	{
		double t = (double)i / POINTS;

		// 1. 正弦波
		double sine = sin(2 * PI * t); // [-1, 1]
		wave_table[SINE][i] = (uint16_t)(sine * amplitude + offset + 0.5);

		// 2. 方波
		wave_table[SQUARE][i] = (sine >= 0) ? (uint16_t)(offset + amplitude + 0.5) : (uint16_t)(offset - amplitude + 0.5);

		// 3. 三角波
		double triangle = 2.0 * fabs(2.0 * (t - floor(t + 0.5))) - 1.0;
		wave_table[TRIANGLE][i] = (uint16_t)(triangle * amplitude + offset + 0.5);

		// 4. 锯齿波
		double sawtooth = 2.0 * (t - floor(t)) - 1.0;
		wave_table[SAWTOOTH][i] = (uint16_t)(sawtooth * amplitude + offset + 0.5);
	}
}

void init_wave_tables_sin(double amplitude_ratio)
{
	if (amplitude_ratio < 0.0)
		amplitude_ratio = 0.0;
	if (amplitude_ratio > 1.0)
		amplitude_ratio = 1.0;

	double offset = (MAX_AMPLITUDE - 1) / 2.0;	 // 8191.5
	double amplitude = offset * amplitude_ratio; // 振幅缩放

	for (int i = 0; i < POINTS; i++)
	{
		double t = (double)i / POINTS;
		// 1. 正弦波
		double sine = sin(2 * PI * t); // [-1, 1]
		wave_table[SINE][i] = (uint16_t)(sine * amplitude + offset + 0.5);
	}
}

/* 获取波形值函数（高效查表）
 * @param index    采样点索引（自动处理周期）
 * @param type     波形类型（SINE/SQUARE/TRIANGLE/SAWTOOTH）
 * @return         14位幅度值 (0-16383)
 */
uint16_t get_wave_value(uint32_t index, WaveformType type)
{
	return wave_table[type][index % POINTS];
}

void send_SW_data(WaveformType type)
{
	// uint32_t DDS_1_freq = 0;
	// uint16_t DDS_1_phase = 0;
	u16 i = 0;
	// DDS_1_freq = calculate_dds_fcw(SW_Freq, DDS_FS, DDS_PHASE_WIDTHE); // Sw
	// DDS_1_phase = calculate_dds_phase_offset(SW_Phase);
	*(vu16 *)reg_addr(0) = 1;
	*(vu16 *)reg_addr(1) = 4096;
	for (i = 0; i < 4096; i++) // 发送数据给FPGA
	{
		*(vu16 *)reg_addr(i) = get_wave_value(i, type);
	}
	*(vu16 *)reg_addr(60000) = 0;

	// *(vu16 *)reg_addr(0) = 0;
	// *(vu16 *)reg_addr(4) = DDS_1_freq >> 16;
	// *(vu16 *)reg_addr(5) = DDS_1_freq;
	// *(vu16 *)reg_addr(6) = DDS_1_phase;
	// *(vu16 *)reg_addr(60000) = 0;
}

void send_CW_data(uint16_t *data)
{
	// uint32_t DDS_1_freq = 0;
	// uint16_t DDS_1_phase = 0;
	u16 i = 0;
	// DDS_1_freq = calculate_dds_fcw(SW_Freq, DDS_FS, DDS_PHASE_WIDTHE); // Sw
	// DDS_1_phase = calculate_dds_phase_offset(SW_Phase);
	*(vu16 *)reg_addr(0) = 1;
	*(vu16 *)reg_addr(1) = 4096;
	for (i = 0; i < 4096; i++) // 发送数据给FPGA
	{
		*(vu16 *)reg_addr(i) = data[i];
	}
	*(vu16 *)reg_addr(60000) = 0;

	// *(vu16 *)reg_addr(0) = 0;
	// *(vu16 *)reg_addr(4) = DDS_1_freq >> 16;
	// *(vu16 *)reg_addr(5) = DDS_1_freq;
	// *(vu16 *)reg_addr(6) = DDS_1_phase;
	// *(vu16 *)reg_addr(60000) = 0;
}

void send_Freq1_data(double SW_Freq, double SW_Phase)
{
	uint32_t DDS_1_freq = 0;
	uint16_t DDS_1_phase = 0;
	DDS_1_freq = calculate_dds_fcw(SW_Freq, DDS_FS, DDS_PHASE_WIDTHE); // Sw
	DDS_1_phase = calculate_dds_phase_offset(SW_Phase);
	*(vu16 *)reg_addr(0) = 0;
	*(vu16 *)reg_addr(4) = DDS_1_freq >> 16;
	*(vu16 *)reg_addr(5) = DDS_1_freq;
	*(vu16 *)reg_addr(6) = DDS_1_phase;
	*(vu16 *)reg_addr(60000) = 0;
}

void send_Freq2_data(double SW_Freq, double SW_Phase)
{
	uint32_t DDS_1_freq = 0;
	uint16_t DDS_1_phase = 0;
	DDS_1_freq = calculate_dds_fcw(SW_Freq, DDS_FS, DDS_PHASE_WIDTHE); // Sw
	DDS_1_phase = calculate_dds_phase_offset(SW_Phase);
	*(vu16 *)reg_addr(0) = 0;
	*(vu16 *)reg_addr(7) = DDS_1_freq >> 16;
	*(vu16 *)reg_addr(8) = DDS_1_freq;
	*(vu16 *)reg_addr(9) = DDS_1_phase;
	*(vu16 *)reg_addr(60000) = 0;
}

// void send_CW_data(double CW_Freq, double CW_Phase, WaveformType type)
//{
//	uint32_t DDS_2_freq = 0;
//	uint16_t DDS_2_phase = 0;
//	u16 i = 0;
//	DDS_2_freq = calculate_dds_fcw(CW_Freq, DDS_FS, DDS_PHASE_WIDTHE); // Sw
//	DDS_2_phase = calculate_dds_phase_offset(CW_Phase);
//	*(vu16 *)reg_addr(0) = 2;
//	*(vu16 *)reg_addr(1) = 4096;
//	for (i = 0; i < 4096; i++) // 发送数据给FPGA
//	{
//		*(vu16 *)reg_addr(i) = get_wave_value(i, type);
//	}
//	*(vu16 *)reg_addr(60000) = 0;
//	*(vu16 *)reg_addr(0) = 0;
//	*(vu16 *)reg_addr(7) = DDS_2_freq >> 16;
//	*(vu16 *)reg_addr(8) = DDS_2_freq;
//	*(vu16 *)reg_addr(9) = DDS_2_phase;
//	*(vu16 *)reg_addr(60000) = 0;
// }

void AD_get_vel()
{
	__disable_irq();
	uint16_t delay = 2000;
	uint16_t i = 0;
	uint16_t Flag = 0;
	uint16_t value = 0;
	*(vu16 *)reg_addr(0) = 0;
	*(vu16 *)reg_addr(18) = 0xAAAA;
	*(vu16 *)reg_addr(60000) = 0;
	while (Flag == 0)
	{
		*(vu16 *)reg_addr(0) = 5;
		value = *(vu16 *)reg_addr(18);
		*(vu16 *)reg_addr(60000) = 0;
		if (value == 0x5555)

		{
			Flag = 1;
		}
	}
	*(vu16 *)reg_addr(0) = 6;
	for (i = 0; i < 4096; i++)
	{
		adc_buffer_a[i] = *(vu16 *)reg_addr(i);
	}
	*(vu16 *)reg_addr(60000) = 0;
	while (Flag == 0)
	{
		*(vu16 *)reg_addr(0) = 6;
		value = *(vu16 *)reg_addr(18);
		*(vu16 *)reg_addr(60000) = 0;
		if (value == 0x5555)

		{
			Flag = 1;
		}
	}
	*(vu16 *)reg_addr(0) = 7;
	for (i = 0; i < 4096; i++)
	{
		adc_buffer_b[i] = *(vu16 *)reg_addr(i);
	}
	*(vu16 *)reg_addr(60000) = 0;
	__enable_irq();
}
