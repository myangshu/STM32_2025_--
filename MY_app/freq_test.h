#ifndef Freq_tets_h
#define Freq_tets_h
#include "stm32f4xx_hal.h"
#include "FMC_driver.h"
#include "delay.h"
#include "key.h"
#include "AD9833.h"

#define freq_test_low 20
#define freq_test_high 2000000

#define FREQ_POINT_COUNT 300

#include "FFT.h"

typedef enum filter_type
{
	FILTER_TYPE_BANDPASS,
	FILTER_TYPE_BANDSTOP,
	FILTER_TYPE_LOWPASS,
	FILTER_TYPE_HIGHPASS,
	FILTER_ERROR
} filter_type_t;
#include "timer.h"

typedef enum passby_model
{
	HIGH_PASS,
	LOW_PASS,
	BAND_PASS,
	BAND_STOP,
	NONE
} passby_model_t;




extern __IO uint8_t lockphase;
extern FFT_main_struct FFT_struct;

void test_out_init(void);
void freq_scan_test(void);
void passby_output_set(void);
void output_pp_set(float32_t A_desired);
float32_t get_dac_amplitude_for_output(float32_t f_target, float32_t A_desired);
void dac_amplitude_set(float32_t f_target, float32_t A_desired,uint8_t passby_model);
filter_type_t Filter_identification(void);
float32_t FFT_test_frequency(void);
void lock_phase(void);
#endif















