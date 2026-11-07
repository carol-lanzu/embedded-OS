#ifndef ADC_H
#define ADC_H

#include <stdint.h>
#include <stdbool.h>

#ifndef FCY
#define FCY                         4000000UL
#endif


#ifndef ADC_PCFG_CONFIG
#define ADC_PCFG_CONFIG             0xFFDF
#endif


#ifndef ADC_ADCS_CONFIG
#define ADC_ADCS_CONFIG             4
#endif


#ifndef ADC_SAMPLE_TIME_CYCLES
#define ADC_SAMPLE_TIME_CYCLES      50
#endif


#ifndef ADC_TIMEOUT_LIMIT
#define ADC_TIMEOUT_LIMIT           20000UL
#endif

 //canal maximo suportado pelo multiplexador MUX A (AN0 a AN15)
#define ADC_MAX_CHANNEL             15

//conversao nao terminou dentro do tempo limite estipulado (estouro de timeout)
#define ADC_ERROR_TIMEOUT           (-1)

//canal informado e invalido (maior que ADC_MAX_CHANNEL)
#define ADC_ERROR_INVALID_CHANNEL   (-2)

//modulo ADC nao esta habilitado (ADON == 0)
#define ADC_ERROR_NOT_ENABLED       (-3)


void adc_init(void);

int16_t adc_read(uint8_t channel);

#endif /* ADC_H */
