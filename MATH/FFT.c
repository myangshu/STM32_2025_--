#include "fft.h"

#ifdef FFT_SIZE

#define NUM_PEAKS 5

float32_t fft_input[2 * FFT_SIZE] __attribute__((section(".SDRAM")));  // 实部和虚部交替
float32_t fft_input2[2 * FFT_SIZE] __attribute__((section(".SDRAM"))); // 实部和虚部交替
float32_t fft_output[2 * FFT_SIZE] __attribute__((section(".SDRAM"))); // 幅值谱
float32_t samp[FFT_SIZE] __attribute__((section(".SDRAM")));
#else
extern float32_t DFT_input[2 * DFT_SIZE];
extern float32_t mag_out[DFT_SIZE / 2];
#endif

void window_rectangular_f32(float32_t *dst, uint32_t length)
{
	for (uint32_t i = 0; i < length; i++)
	{
		dst[i] = 1.0f;
	}
}

void window_hamming_f32(float32_t *dst, uint32_t length)
{
	for (uint32_t i = 0; i < length; i++)
	{
		dst[i] = 0.54f - 0.46f * cosf(2.0f * PI * i / (length - 1));
	}
}

void window_hanning_f32(float32_t *dst, uint32_t length)
{
	for (uint32_t i = 0; i < length; i++)
	{
		dst[i] = 0.5f * (1.0f - cosf(2.0f * PI * i / (length - 1)));
	}
}

void window_bartlett_f32(float32_t *dst, uint32_t length)
{
	for (uint32_t i = 0; i < length; i++)
	{
		dst[i] = 1.0f - fabsf((2.0f * i - (length - 1)) / (float32_t)(length - 1));
	}
}

void FFT_init(FFT_main_struct *FFT_struct,
			  float32_t FFT_FS,
			  uint16_t dc_component,
			  uint8_t FFT_DFT, // 0-FFT,1-DFT
			  FFT_window_type type)
{
#ifdef FFT_SIZE
	FFT_struct->fft_input = fft_input;
	FFT_struct->fft_output = fft_output;
	FFT_struct->samp = samp;
	FFT_struct->FFT_FS = FFT_FS;
	FFT_struct->dc_component = dc_component;
	FFT_struct->type = type;
	FFT_struct->adc_Vpp = 10.0f; // 默认 Vpp 为 3.3V
	FFT_struct->adc_bits = 12;	 // 默认 ADC 位宽为 12 位

	switch (type)
	{
	case type_Rectangular:
		break;
	case type_hamming:
		window_hamming_f32(samp, FFT_SIZE);
		break;
	case type_hanning:
		window_hanning_f32(samp, FFT_SIZE);
		break;
	case type_bartlett:
		window_bartlett_f32(samp, FFT_SIZE);
		break;
	default:
		printf("#error:Window function not implemented");
		break;
	}
#else

	FFT_struct->fft_input = DFT_input;
	FFT_struct->fft_output = mag_out;
	FFT_struct->samp = NULL;
	FFT_struct->FFT_FS = FFT_FS;
	FFT_struct->dc_component = dc_component;
	FFT_struct->type = type;
	FFT_struct->adc_Vpp = 3.3f; // 默认 Vpp 为 3.3V
	FFT_struct->adc_bits = 12;	// 默认 ADC 位宽为 12 位

#endif
}

#ifdef FFT_SIZE

void prepare_fft_input(FFT_main_struct *FFT_struct, uint16_t *gADCSamples)
{
	for (uint32_t i = 0; i < FFT_SIZE; i++)
	{
		// 实部为 ADC 值转换为浮点（可选择减去平均值去直流偏移）dc_component
		fft_input[2 * i] = ((float32_t)(gADCSamples[i]) - FFT_struct->dc_component) * samp[i];
		fft_input[2 * i + 1] = 0.0f;
	}
}

void prepare_fft_input2(FFT_main_struct *FFT_struct, uint16_t *gADCSamples)
{
	for (uint32_t i = 0; i < FFT_SIZE; i++)
	{
		// 实部为 ADC 值转换为浮点（可选择减去平均值去直流偏移）dc_component
		fft_input2[2 * i] = ((float32_t)(gADCSamples[i]) - FFT_struct->dc_component) * samp[i];
		fft_input2[2 * i + 1] = 0.0f;
	}
}

void prepare_fft_input_whitoutwindow(FFT_main_struct *FFT_struct, uint16_t *gADCSamples)
{
	for (uint32_t i = 0; i < FFT_SIZE; i++)
	{
		// 实部为 ADC 值转换为浮点（可选择减去平均值去直流偏移）dc_component
		fft_input[2 * i] = ((float32_t)(gADCSamples[i]) - FFT_struct->dc_component);
		fft_input[2 * i + 1] = 0.0f;
	}
}

void perform_fft(FFT_main_struct *FFT_struct)
{
	// 1. 执行 FFT（使用 CMSIS 提供的常量结构体）
	arm_cfft_instance_f32 *S = (arm_cfft_instance_f32 *)&arm_cfft_sR_f32_len1024;
	arm_cfft_f32(S, fft_input, 0, 1); // ifftFlag = 0, doBitReverse = 1

	// 2. 计算复数的幅度（频谱）
	arm_cmplx_mag_f32(fft_input, fft_output, FFT_SIZE);
}

void print_fft_result(FFT_main_struct *FFT_struct)
{
	uint32_t max_index = 0;
	float32_t max_value = 0;

	arm_max_f32(fft_output, FFT_SIZE / 2, &max_value, &max_index);

	// 计算频率 = max_index * (Fs / N)
	float32_t fs = FFT_struct->FFT_FS;
	float32_t frequency = ((float32_t)max_index * fs) / FFT_SIZE;

	// 频谱一半，正负电压一般，求出峰峰值：
	//	float32_t voltage_peak = (max_value / FFT_SIZE) * (3.3 / 4095) *4 ;
	float32_t voltage_peak = (max_value / (float32_t)FFT_SIZE) * (FFT_struct->adc_Vpp / ((1 << FFT_struct->adc_bits))) * 4 * 1.8318518f;
	//	for(int i = 0;i<FFT_SIZE/2;i++){
	//		printf("%f\n",fft_output[i]);
	//		Delay_ms(1);
	//	}
	printf("单点基波频率: %.2f Hz 单点峰峰值: %.4f Vpp\n", frequency, voltage_peak);
}

uint8_t select_max(FFT_main_struct *FFT_struct, uint16_t *n_peak, float *v_peak, float *f_peak, float *p_peak)
{
	float peak_values[NUM_PEAKS] = {0};
	int peak_indices[NUM_PEAKS] = {0};
	float SF = (double)FFT_struct->FFT_FS / FFT_SIZE;

	for (int i = 1; i < FFT_SIZE / 2 - 1; i++) // 避开直流分量和高频镜像
	{
		float value = fft_output[i];
		// 判断是否是局部峰值
		if (value > fft_output[i - 1] && value > fft_output[i + 1])
		{
			// 插入到当前峰值列表（选择前 NUM_PEAKS 个最大的）
			for (int j = 0; j < NUM_PEAKS; j++)
			{
				if (value > peak_values[j])
				{
					// 后移较小的值
					for (int k = NUM_PEAKS - 1; k > j; k--)
					{
						peak_values[k] = peak_values[k - 1];
						peak_indices[k] = peak_indices[k - 1];
					}
					peak_values[j] = value;
					peak_indices[j] = i;
					break;
				}
			}
		}
	}

	// 计算每个峰值对应的频率、幅值（带窗函数修正）
	for (int i = 0; i < NUM_PEAKS; i++)
	{
		n_peak[i] = peak_indices[i];

		float energy = 0.0f;

		// 累加 ±2 个频点的平方和，做带宽合并
		for (int p = -2; p <= 2; p++)
		{
			int idx = peak_indices[i] + p;
			if (idx >= 0 && idx < FFT_SIZE / 2)
			{
				// ADC 数值 → 电压，并归一化
				float voltage = (fft_output[idx] / FFT_SIZE) * (FFT_struct->adc_Vpp / ((1 << FFT_struct->adc_bits)));
				energy += voltage * voltage;
			}
		}

		// 计算峰峰值
		float amplitude = sqrtf(energy) * 4.0f;

		// // 如果使用了窗函数，进行幅度补偿
		// if (ADC_Win_flag == 1)

		amplitude *= 1.6081518f;

		v_peak[i] = amplitude;		// 峰峰值（Vpp）
		f_peak[i] = SF * n_peak[i]; // 频率 = bin × 分辨率
		p_peak[i] = atan2f(fft_input[2 * n_peak[i]], fft_input[2 * n_peak[i] + 1]);
	}
	float32_t h1 = v_peak[1] / v_peak[0];
	float32_t h2 = v_peak[2] / v_peak[1];
	if (h1 > 0.22f)
	{
		printf("方波信号\n");
		for (uint8_t i = 0; i < NUM_PEAKS; i++)
		{
			printf("点位%d: 频率=%.2fHz, 峰峰值=%.4fVpp, 相位=%.4f\n",
				   i + 1, f_peak[i], v_peak[i] * 0.3364028118f, p_peak[i]);
		}
		return 3;
	}
	else if (h1 > 0.08f)
	{
		printf("三角波信号\n");
		for (uint8_t i = 0; i < NUM_PEAKS; i++)
		{
			printf("点位%d: 频率=%.2fHz, 峰峰值=%.4fVpp, 相位=%.4f\n",
				   i + 1, f_peak[i], v_peak[i] * 0.53111729294478f, p_peak[i]);
		}
		return 2;
	}
	else
	{
		printf("正弦波信号\n");
		for (uint8_t i = 0; i < NUM_PEAKS; i++)
		{
			printf("点位%d: 频率=%.2fHz, 峰峰值=%.4fVpp, 相位=%.4f\n",
				   i + 1, f_peak[i], v_peak[i] * 0.43116032719836, p_peak[i]);
		}
		return 1;
	}
}

void process_adc_fft(FFT_main_struct *FFT_struct, uint16_t *gADCSamples)
{

	//	uint8_t signal_type = 0;
	//	uint16_t n_peak[NUM_PEAKS] = {0};
	//	float v_peak[NUM_PEAKS] = {0};
	//	float f_peak[NUM_PEAKS] = {0};
	//	float p_peak[NUM_PEAKS] = {0};
	//	prepare_fft_input(FFT_struct, gADCSamples); // 将 uint16_t 转换为复数 float32_t
	//	perform_fft(FFT_struct);					// 执行 FFT 变换
	//	print_fft_result(FFT_struct);				// 输出最大幅值频率
	//	signal_type = select_max(FFT_struct, n_peak, v_peak, f_peak, p_peak);
	//	HMI_data_Parameter->page_1_Frequency1 = f_peak[0];
	//	HMI_data_Parameter->page_1_Voltage1 = v_peak[0];
	//	HMI_data_Parameter->page_1_Frequency3 = f_peak[1];
	//	HMI_data_Parameter->page_1_Voltage3 = v_peak[1];
	//	HMI_data_Parameter->page_1_Frequency5 = f_peak[2];
	//	HMI_data_Parameter->page_1_Voltage5 = v_peak[2];
	//	HMI_data_Parameter->page_1_Frequency7 = f_peak[3];
	//	HMI_data_Parameter->page_1_Voltage7 = v_peak[3];
	//	HMI_data_Parameter->page_2_Frequency1 = f_peak[4];
	//	HMI_data_Parameter->page_2_Voltage1 = v_peak[4];
	//	switch (signal_type)
	//	{
	//	case 3:
	//		HMI_data_Parameter->waveform = (uint8_t *)"方波";
	//		break;
	//	case 2:
	//		HMI_data_Parameter->waveform = (uint8_t *)"三角波";
	//		break;
	//	case 1:
	//		HMI_data_Parameter->waveform = (uint8_t *)"正弦波";
	//		break;
	//	}
}

float32_t freq_response[2 * FFT_SIZE];

//FFT扫频计算幅频和相频
float32_t PP_test(FFT_main_struct *FFT_struct,
				  uint16_t *gADCSamples,
				  uint16_t *gADCSamples2,
				  uint32_t freq,
				  float32_t *PP,
				  float32_t *ph,
				  uint32_t FS)
{
	prepare_fft_input(FFT_struct, gADCSamples);
	prepare_fft_input2(FFT_struct, gADCSamples2);

	arm_cfft_instance_f32 *S = (arm_cfft_instance_f32 *)&arm_cfft_sR_f32_len4096;
	arm_cfft_f32(S, fft_input, 0, 1); // ifftFlag = 0, doBitReverse = 1
	arm_cfft_f32(S, fft_input2, 0, 1);

	uint32_t bin_index = (uint32_t)(((uint64_t)freq * FFT_SIZE) / FS);
	if (bin_index >= FFT_SIZE / 2)
		return 0.0f;

	float32_t real = fft_input[2 * bin_index];
	float32_t imag = fft_input[2 * bin_index + 1];
	float32_t real2 = fft_input2[2 * bin_index];
	float32_t imag2 = fft_input2[2 * bin_index + 1];

	float32_t magnitude = sqrtf(real * real + imag * imag);

	*PP = (magnitude / (float32_t)FFT_SIZE) * (FFT_struct->adc_Vpp / ((1 << FFT_struct->adc_bits))) * 4 * 1.9227682f;

	float32_t phase = atan2f(imag, real) - atan2f(imag2, real2);
	if (phase > PI)
	{
		phase -= 2.0f * PI;
	}
	else if (phase < -PI)
	{
		phase += 2.0f * PI;
	}
	*ph = phase;

	return 1;
}
/**
 * @brief  对ADC信号进行频域滤波并输出时域波形。
 *
 * @details 通过FFT将信号转换到频域，与插值后的频率响应相乘，
 *          再通过IFFT转换回时域，最终输出处理后的信号。
 *
 * @param  FFT_struct      [in]  FFT结构体指针 (当前未使用)。
 * @param  freq_axis       [in]  频率响应的频率轴数组。
 * @param  gADCSamples     [in]  输入的ADC采样数据。
 * @param  output_signal   [out] 处理后的输出信号。
 * @param  freq_test_result[in]  系统的频率响应数据。
 * @param  freq_num        [in]  ADC采样频率。
 *
 * @note
 * - 依赖全局数组 fft_input, fft_output, freq_response。
 * - 输出信号进行了偏移和缩放以适配DAC范围。
 */
void out_put_calculate(FFT_main_struct *FFT_struct,
					   float32_t *freq_axis,
					   float32_t *gADCSamples,
					   uint16_t *output_signal,
					   float32_t freq_test_result[][FREQ_POINT_COUNT],
					   float32_t freq_num)
{

	// prepare_fft_input_whitoutwindow(FFT_struct, gADCSamples);
	for (uint16_t i = 0; i < FFT_SIZE; i++)
	{
		fft_input[2 * i] = (float32_t)gADCSamples[i];
		fft_input[2 * i + 1] = 0.0f;
	}
	
	arm_cfft_instance_f32 *S = (arm_cfft_instance_f32 *)&arm_cfft_sR_f32_len4096;

	// 3. 正向 FFT
	arm_cfft_f32(S, fft_input, 0, 1); // (实例, 数据, ifft_flag=0, bit_reverse=1)

	// Step 3: 插值频率响应（复数 H(f)）到 FFT 频点
	for (int i = 0; i < FFT_SIZE; i++)
	{
		// 计算对应频率，考虑负频率区间
		float freq = 0.0f;
		if (i <= FFT_SIZE / 2)
		{
			freq = i * freq_num / FFT_SIZE; // 正频率 0 ~ Fs/2
		}
		else
		{
			freq = (i - FFT_SIZE) * freq_num / FFT_SIZE; // 负频率
		}

		float H_real = 0.0f, H_imag = 0.0f;

		// 线性插值（正负频率都插值）
		for (int j = 0; j < FREQ_POINT_COUNT - 1; j++)
		{
			float f1 = freq_axis[j];
			float f2 = freq_axis[j + 1];
			if (freq >= f1 && freq <= f2)
			{
				float ratio = (freq - f1) / (f2 - f1);
				float mag = freq_test_result[0][j] * (1 - ratio) + freq_test_result[0][j + 1] * ratio;
				float phase1 = freq_test_result[1][j];
				float phase2 = freq_test_result[1][j + 1];
				float phase = phase1 * (1 - ratio) + phase2 * ratio;
				H_real = mag * cosf(phase);
				H_imag = mag * sinf(phase);
				break;
			}
		}

		//		freq_response[2 * i] = H_imag;
		//		freq_response[2 * i + 1] = -H_real;
		freq_response[2 * i] = H_real;
		freq_response[2 * i + 1] = H_imag;
	}
	for (int i = FFT_SIZE / 2 + 1; i < FFT_SIZE; i++)
	{
		freq_response[2 * i] = freq_response[2 * (FFT_SIZE - i)];		   // 实部取共轭对称
		freq_response[2 * i + 1] = -freq_response[2 * (FFT_SIZE - i) + 1]; // 虚部取负
	}

	// 4. 频率响应乘法
	for (int i = 0; i < FFT_SIZE; i++)
	{
		float64_t real_x = fft_input[2 * i];
		float64_t imag_x = fft_input[2 * i + 1];
		float64_t real_h = freq_response[2 * i];
		float64_t imag_h = freq_response[2 * i + 1];

		// 复数乘法：Y = X * H
		fft_output[2 * i] = (real_x * real_h) - (imag_x * imag_h);
		fft_output[2 * i + 1] = real_x * imag_h + imag_x * real_h;
	}

	// 5. IFFT
	arm_cfft_f32(S, fft_output, 1, 1); // ifft_flag = 1

	// 6. 提取实部作为输出
	for (int i = 0; i < FFT_SIZE; i++)
	{
		output_signal[i] = (uint16_t)((fft_output[2 * i] + 8000)); // 仅取实部
	}
}

//FFT计算相位差
float32_t phase_detect(
    FFT_main_struct *FFT_struct,
    uint16_t *gADCSamples,
    uint16_t *gADCSamples2,
    float32_t freq,
	float32_t FS)
{
	prepare_fft_input(FFT_struct, gADCSamples);
	prepare_fft_input2(FFT_struct, gADCSamples2);
	
	arm_cfft_instance_f32 *S = (arm_cfft_instance_f32 *)&arm_cfft_sR_f32_len4096;
	arm_cfft_f32(S, fft_input, 0, 1); // ifftFlag = 0, doBitReverse = 1
	arm_cfft_f32(S, fft_input2, 0, 1);

	uint32_t bin_index = (uint32_t)(((uint64_t)freq * FFT_SIZE) / FS);
	if (bin_index >= FFT_SIZE / 2)
		return 0.0f;

	float32_t real = fft_input[2 * bin_index];
	float32_t imag = fft_input[2 * bin_index + 1];
	float32_t real2 = fft_input2[2 * bin_index];
	float32_t imag2 = fft_input2[2 * bin_index + 1];

	float32_t phase = atan2f(imag, real);
	float32_t phase2 = atan2f(imag2, real2);

	// 计算相位差
	float32_t phase_diff = phase2 - phase;
	if (phase_diff > PI)
		phase_diff -= 2.0f * PI;
	else if (phase_diff < -PI)
		phase_diff += 2.0f * PI;

	return phase_diff;
}

float32_t freq_calculate(   FFT_main_struct *FFT_struct,
    						uint16_t *gADCSamples,
							float32_t FS)
{
	prepare_fft_input(FFT_struct, gADCSamples);

	arm_cfft_instance_f32 *S = (arm_cfft_instance_f32 *)&arm_cfft_sR_f32_len4096;

	arm_cfft_f32(S, fft_input, 0, 1); // ifftFlag = 0, doBitReverse = 1

	arm_cmplx_mag_f32(fft_input, fft_output, FFT_SIZE);

	float32_t max_index = 0;
	float32_t max_value = 0;

	for (uint16_t i = 2; i < FFT_SIZE / 2; i++)
	{
		if (fft_output[i] > max_value)
		{
			max_index = i;
			max_value = fft_output[i];
		}
		
	}

	return (max_index * FS) / FFT_SIZE;
}




#endif
