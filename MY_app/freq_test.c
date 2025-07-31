#include "freq_test.h"
#define freq_test_low 20
#define freq_test_high 3000
#define freq_test_step 20
#define FREQ_POINT_COUNT ((freq_test_high - freq_test_low) / freq_test_step + 1)

float32_t freq_test_result[2][FREQ_POINT_COUNT]; // 保存测试结果 0-幅值 1-相位

float32_t freq_axis[FREQ_POINT_COUNT];

float32_t output_signal[FFT_SIZE];
void freq_test(void)
{
	uint32_t i;
	for (i = freq_test_low; i <= freq_test_high; i += freq_test_step)
	{
		send_Freq1_data(i, 0);
		delay_ms(5);
		AD_ready = 1;
		while (AD_ready)
			;
		PP_test(&FFT_struct, (uint16_t *)adc_buffer_a, i, &freq_test_result[0][(i - freq_test_low) / freq_test_step], &freq_test_result[1][(i - freq_test_low) / freq_test_step]);
	}
	for (i = 0; i < (freq_test_high - freq_test_low) / freq_test_step + 1; i++)
	{
		printf("%d,%.6f,%.6f\n", freq_test_low + i * freq_test_step, freq_test_result[0][i], freq_test_result[1][i] * 180.0f / PI);
	}
}



void passby_output_set()
{
	AD_get_vel();
	for (int i = 0; i < FREQ_POINT_COUNT; i++)
	{
		freq_axis[i] = freq_test_low + i * freq_test_step;
	}
	out_put_calculate(&FFT_struct, freq_axis, (uint16_t *)adc_buffer_a, output_signal);
}


/**
 * @brief  计算 DAC 所需输出幅值，以获得设定频率下滤波器输出为期望幅值
 * @param  f_target   目标频率 (Hz)，精度任意
 * @param  A_desired  希望滤波器输出的幅值 (V)
 * @return 计算出的 DAC 输出幅值 (V)，若频率超出范围或响应为0则返回0
 */
float32_t get_dac_amplitude_for_output(float32_t f_target, float32_t A_desired)
{
    // 边界检查
    if (f_target <= freq_test_low)
        return (freq_test_result[0][0] > 0.0001f) ? (A_desired / freq_test_result[0][0]) : 0.0f;
    if (f_target >= freq_test_high)
        return (freq_test_result[0][FREQ_POINT_COUNT - 1] > 0.0001f) ? (A_desired / freq_test_result[0][FREQ_POINT_COUNT - 1]) : 0.0f;

    // 查找 f_target 所在频率区间 [f1, f2]
    for (uint16_t i = 0; i < FREQ_POINT_COUNT - 1; i++)
    {
        float32_t f1 = freq_test_low + i * freq_test_step;
        float32_t f2 = f1 + freq_test_step;

        if (f_target >= f1 && f_target <= f2)
        {
            float32_t H1 = freq_test_result[0][i];
            float32_t H2 = freq_test_result[0][i + 1];

            float32_t ratio = (f_target - f1) / (f2 - f1);
            float32_t H_interp = H1 + (H2 - H1) * ratio;

            return (H_interp > 0.0001f) ? (A_desired / H_interp) : 0.0f;
        }
    }

    return 0.0f;  // fallback
}

void dac_amplitude_set(float32_t f_target, float32_t A_desired)
{
	float32_t amplitude = get_dac_amplitude_for_output(f_target, A_desired);
	if (amplitude > 0.0f)
	{
		init_wave_tables_sin(amplitude * 0.156480); // 转换为DAC幅度
		send_SW_data(SINE);  // 通道1
		send_Freq1_data(f_target, 0);
	}
	else
	{
		printf("无法计算 DAC 输出幅值，频率或响应无效\n");
	}
}


