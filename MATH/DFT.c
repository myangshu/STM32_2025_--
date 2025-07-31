#include "FFT.h"
#ifdef DFT_SIZE
#define NUM_PEAKS 5
#define PI 3.14159265358979f
float32_t DFT_input[2*DFT_SIZE];
float32_t mag_out[DFT_SIZE/2];

// 计算DFT并返回幅值谱
void compute_dft(float32_t *input, float32_t *mag_out)
{
    for (int k = 0; k < DFT_SIZE/2; k++) {
        float32_t sum_re = 0;
        float32_t sum_im = 0;
        for (int n = 0; n < DFT_SIZE; n++) {
            float32_t angle = 2.0f * PI * k * n / DFT_SIZE;
            sum_re += input[n] * arm_cos_f32(angle);
            sum_im -= input[n] * arm_sin_f32(angle);
        }
        arm_sqrt_f32(sum_re * sum_re + sum_im * sum_im, &mag_out[k]);
    }
}
//求特定频点的相位
float compute_dft_single_freq(FFT_main_struct *FFT_struct, int f_target)
{
	float32_t result;
	int k = (int)( (float)DFT_SIZE * f_target / FFT_struct->FFT_FS + 0.5f ); 
	float32_t sum_re = 0;
	float32_t sum_im = 0;
	for (int n = 0; n < DFT_SIZE; n++) {
		float32_t angle = 2.0f * PI * k * n / DFT_SIZE;
		sum_re += DFT_input[n] * arm_cos_f32(angle);
		sum_im -= DFT_input[n] * arm_sin_f32(angle);
	}
//    return sqrtf(sum_re*sum_re + sum_im*sum_im);
	arm_atan2_f32(sum_im, sum_re, &result);
	return result;
}


void prepare_dft_input(FFT_main_struct *FFT_struct,uint16_t *gADCSamples)
{
    for (uint32_t i = 0; i < DFT_SIZE; i++)
    {
        // 实部为 ADC 值转换为浮点（可选择减去平均值去直流偏移）dc_component
        DFT_input[2 * i]     = ((float32_t)(gADCSamples[i]) - FFT_struct->dc_component);
        DFT_input[2 * i + 1] = 0.0f;
    }
}


//寻找谐波幅值及对应频率
void select_max_dft(FFT_main_struct *FFT_struct,uint16_t *n_peak, float *v_peak, float *f_peak)
{
    float peak_values[NUM_PEAKS] = {0};
    int peak_indices[NUM_PEAKS] = {0};
    float SF = FFT_struct->FFT_FS / DFT_SIZE;

    for (int i = 3; i < DFT_SIZE / 2 - 1; i++) // 避开直流分量和高频镜像
    {
        float value = mag_out[i];
        // 判断是否是局部峰值
        if (value > mag_out[i - 1] && value > mag_out[i + 1])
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
			if (idx >= 0 && idx < DFT_SIZE / 2)
			{
				// ADC 数值 → 电压，并归一化
				float voltage = (mag_out[idx] / DFT_SIZE) 
							* (FFT_struct->adc_Vpp / ((1 << FFT_struct->adc_bits)));
				energy += voltage * voltage;
			}
		}

		// 计算峰峰值
		float amplitude = sqrtf(energy) * 4.0f;

		// // 如果使用了窗函数，进行幅度补偿
		// if (ADC_Win_flag == 1)

		// amplitude *= 1.6081518f;

		v_peak[i] = amplitude;           // 峰峰值（Vpp）
		f_peak[i] = SF * n_peak[i];      // 频率 = bin × 分辨率
	}

}


//处理DFT求频谱工作
int process_dft(FFT_main_struct *FFT_struct,uint16_t *DTF_input_adc)
{
	uint16_t n_peak[NUM_PEAKS] = {0};
	float v_peak[NUM_PEAKS] = {0};
	float f_peak[NUM_PEAKS] = {0};

	// 准备输入数据
	prepare_dft_input(FFT_struct,(uint16_t *)gADCSamples);

	compute_dft(DFT_input, mag_out);


	select_max_dft(FFT_struct,n_peak,v_peak,f_peak);
	// 找最大幅值及对应频率
	float32_t max_mag = 0;
	int max_idx = 0;
	for (int i = 1; i < DFT_SIZE/2; i++) {
		if (mag_out[i] > max_mag) {
			max_mag = mag_out[i];
			max_idx = i;
		}
	}
	
	for(uint16_t i =0;i<DFT_SIZE/2;i++){
		printf("%f\n",mag_out[i]);
		Delay_us(20);
	}
	
	float frequency = (float)max_idx * FFT_struct->FFT_FS / DFT_SIZE;
	float voltage_peak = (max_mag / DFT_SIZE) 
					* (FFT_struct->adc_Vpp /  ((1 << FFT_struct->adc_bits) - 1)) 
					* 4;

	printf("频率: %.2f Hz", frequency);
	printf("峰值电压 (Vpeak): %.3f V\n", voltage_peak);
	for (uint8_t i = 0; i < NUM_PEAKS; i++)
	{
		printf("点位 %d: 频率 = %.2f Hz, 峰峰值 = %.4f Vpp\n", 
				i + 1, f_peak[i], v_peak[i]);
	}
	

	return 0;
}






//处理DFT求频点工作
int process_dft_phase(FFT_main_struct *FFT_struct,uint16_t *DTF_input_adc)
{
	uint32_t occ = 0;
	float32_t phase = 0;
	for (int i = 0; i < DFT_SIZE; i++) {
		DFT_input[i] = (float32_t)(gADCSamples[i]) - 2048;
	}
//    compute_dft(DFT_input, mag_out);
	phase = compute_dft_single_freq(FFT_struct,100000.0f);
	
//	printf("phase:%f",phase);
	

	uint8_t i = 0,j;
	if(phase >0)
	{
		i = (uint8_t)(phase / PI * 5.0f);
		for(j = 0;j<i;j++)
		{
			DL_TimerG_setTimerCount(TIMER_1_INST,78U);
		}
	}
	else
	{
		i = (uint8_t)(-phase / PI * 5.0f);
		for(j = 0;j<i;j++)
		{
			DL_TimerG_setTimerCount(TIMER_1_INST,0U);
		}
	}
    return 0;
}
#endif
