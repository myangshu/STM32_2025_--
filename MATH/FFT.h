#ifndef __BSP_FFT__
#define __BSP_FFT__

#include "arm_math.h" 
#include "arm_const_structs.h"
#include <math.h>
#include <stdio.h>


//SIZE宏定义控制功能启用
#define FFT_SIZE (4096)
// #define DFT_SIZE (1000)

typedef enum window_type{
	type_Rectangular,
	type_hamming,
	type_hanning,
	type_bartlett
}FFT_window_type;

typedef struct __FFT_struct{
	float32_t *fft_input;   // 实部和虚部交替
	float32_t *fft_output;      // 幅值谱
	float32_t *samp;            //窗函数存储
	float32_t FFT_FS;
	uint16_t dc_component;
	float adc_Vpp;
	uint8_t adc_bits;
	uint8_t FFT_DFT;				 //0-FFT,1-DFT
	FFT_window_type type;
}FFT_main_struct;

#include "freq_test.h"

void FFT_init(	FFT_main_struct *FFT_struct,
				float32_t FFT_FS,
				uint16_t dc_component,
				uint8_t FFT_DFT,				 //0-FFT,1-DFT
				FFT_window_type type
);
float32_t compute_fft_phase(uint16_t n_peak);
void process_adc_fft(FFT_main_struct *FFT_struct,uint16_t *gADCSamples);
void compute_dft(float32_t *input, float32_t *mag_out);
int process_dft_phase(FFT_main_struct *FFT_struct,uint16_t *DTF_input_adc);
float compute_dft_single_freq(FFT_main_struct *FFT_struct, int f_target);
int process_dft(FFT_main_struct *FFT_struct,uint16_t *DTF_input_adc);

float32_t PP_test(FFT_main_struct *FFT_struct,
				  uint16_t *gADCSamples,
				  uint16_t *gADCSamples2,
				  uint32_t freq,
				  float32_t *PP,
				  float32_t *ph,
				  uint32_t FS);

void out_put_calculate(FFT_main_struct *FFT_struct,
					   float32_t *freq_axis,
					   float32_t *gADCSamples,
					   uint16_t *output_signal,
					   float32_t freq_test_result[][FREQ_POINT_COUNT],
					   float32_t freq_num);
float32_t phase_detect(
    FFT_main_struct *FFT_struct,
    uint16_t *gADCSamples,
    uint16_t *gADCSamples2,
    float32_t freq,
	float32_t FS
);
float32_t freq_calculate(   FFT_main_struct *FFT_struct,
    						uint16_t *gADCSamples,
							float32_t FS);
#endif
