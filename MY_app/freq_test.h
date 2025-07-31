#ifndef Freq_tets_h
#define Freq_tets_h
#include "stm32f4xx_hal.h"
#include "FMC_driver.h"
#include "FFT.h"
#include "delay.h"
#include "key.h"
extern FFT_main_struct FFT_struct;

void freq_test(void);
void passby_output_set(void);
void output_pp_set(float32_t A_desired);
float32_t get_dac_amplitude_for_output(float32_t f_target, float32_t A_desired);
void dac_amplitude_set(float32_t f_target, float32_t A_desired);
#endif















