#include "fft.h"

#ifdef FFT_SIZE

#define NUM_PEAKS 5

float32_t fft_input[2 * FFT_SIZE];   // 实部和虚部交替
float32_t fft_output[FFT_SIZE];      // 幅值谱
float32_t samp[FFT_SIZE] = {1};
#else
extern float32_t DFT_input[2*DFT_SIZE];
extern float32_t mag_out[DFT_SIZE/2];
#endif

void FFT_init(	FFT_main_struct *FFT_struct,
				float32_t FFT_FS,
				uint16_t dc_component,
				uint8_t FFT_DFT,				 //0-FFT,1-DFT
				FFT_window_type type
)
{
#ifdef FFT_SIZE
	FFT_struct->fft_input = fft_input;
	FFT_struct->fft_output = fft_output;
	FFT_struct->samp = samp;
	FFT_struct->FFT_FS = FFT_FS;
	FFT_struct->dc_component = dc_component;
	FFT_struct->type = type;
	FFT_struct->adc_Vpp = 3.3f; // 默认 Vpp 为 3.3V
	FFT_struct->adc_bits = 12;  // 默认 ADC 位宽为 12 位

	switch (type)
		{
			case type_Rectangular:
				break;
			case type_hamming:
				arm_hamming_f32(samp,FFT_SIZE);
				break;
			case type_hanning:
				arm_hanning_f32(samp,FFT_SIZE);
				break;
			case type_bartlett:
				arm_bartlett_f32(samp,FFT_SIZE);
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
	FFT_struct->adc_bits = 12;  // 默认 ADC 位宽为 12 位

#endif
}

#ifdef FFT_SIZE

void prepare_fft_input(FFT_main_struct *FFT_struct,uint16_t *gADCSamples)
{
    for (uint32_t i = 0; i < FFT_SIZE; i++)
    {
        // 实部为 ADC 值转换为浮点（可选择减去平均值去直流偏移）dc_component
        fft_input[2 * i]     = ((float32_t)(gADCSamples[i]) - FFT_struct->dc_component) * samp[i];
        fft_input[2 * i + 1] = 0.0f;
    }
}


void perform_fft(FFT_main_struct *FFT_struct)
{
    // 1. 执行 FFT（使用 CMSIS 提供的常量结构体）
    arm_cfft_instance_f32 *S = (arm_cfft_instance_f32 *)&arm_cfft_sR_f32_len1024;
    arm_cfft_f32(S, fft_input, 0, 1);  // ifftFlag = 0, doBitReverse = 1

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
	
	//频谱一半，正负电压一般，求出峰峰值：
//	float32_t voltage_peak = (max_value / FFT_SIZE) * (3.3 / 4095) *4 ;
	float32_t voltage_peak = (max_value / (float32_t)FFT_SIZE) 
						 * (FFT_struct->adc_Vpp / ((1 << FFT_struct->adc_bits))) 						 * 4 
						 * 1.8318518f;
//	for(int i = 0;i<FFT_SIZE/2;i++){
//		printf("%f\n",fft_output[i]);
//		Delay_ms(1);
//	}
	printf("单点基波频率: %.2f Hz 单点峰峰值: %.4f Vpp\n", frequency, voltage_peak);
}


uint8_t select_max(FFT_main_struct *FFT_struct,uint16_t *n_peak, float *v_peak, float *f_peak, float *p_peak)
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
				float voltage = (fft_output[idx] / FFT_SIZE) 
							* (FFT_struct->adc_Vpp / ((1 << FFT_struct->adc_bits)));
				energy += voltage * voltage;
			}
		}

		// 计算峰峰值
		float amplitude = sqrtf(energy) * 4.0f;

		// // 如果使用了窗函数，进行幅度补偿
		// if (ADC_Win_flag == 1)

		amplitude *= 1.6081518f;

		v_peak[i] = amplitude;           // 峰峰值（Vpp）
		f_peak[i] = SF * n_peak[i];      // 频率 = bin × 分辨率
		p_peak[i] = atan2f(fft_input[2 * n_peak[i]], fft_input[2 * n_peak[i] + 1]);
	}
	float32_t h1 = v_peak[1] / v_peak[0];
	float32_t h2 = v_peak[2] / v_peak[1];
	if(h1 >0.22f)
	{
		printf("方波信号\n");
		for (uint8_t i = 0; i < NUM_PEAKS; i++)
		{
			printf("点位%d: 频率=%.2fHz, 峰峰值=%.4fVpp, 相位=%.4f\n", 
					i + 1, f_peak[i], v_peak[i] * 0.3364028118f, p_peak[i]);
		}
		return 3;
	}
	else if(h1 >0.08f)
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


void process_adc_fft(FFT_main_struct *FFT_struct,uint16_t *gADCSamples)
{

	uint8_t signal_type = 0;
	uint16_t n_peak[NUM_PEAKS] = {0};
	float v_peak[NUM_PEAKS] = {0};
	float f_peak[NUM_PEAKS] = {0};
	float p_peak[NUM_PEAKS] = {0};
    prepare_fft_input(FFT_struct,gADCSamples);   // 将 uint16_t 转换为复数 float32_t
    perform_fft(FFT_struct);         // 执行 FFT 变换
    print_fft_result(FFT_struct);    // 输出最大幅值频率
	signal_type = select_max(FFT_struct,n_peak, v_peak, f_peak, p_peak);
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
#endif






