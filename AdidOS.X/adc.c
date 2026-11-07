#include <xc.h>
#include "adc.h"

void adc_init(void)
{
    //desliga ADC para config
    AD1CON1bits.ADON = 0;

    //config pino AN5 como analógico e entrada digital TRIS = 1
    AD1PCFG = ADC_PCFG_CONFIG;
    TRISB |= (~ADC_PCFG_CONFIG);

    //reseta seleção de canais do MUX
    AD1CHS = 0x0000;

    //config clock interno (TCY) e divisor para TAD
    AD1CON3 = 0x0000;
    AD1CON3bits.ADRC = 0;               
    AD1CON3bits.SAMC = 0;              
    AD1CON3bits.ADCS = ADC_ADCS_CONFIG; // TAD = TCY * (ADCS + 1) 

    //config ref VCC/VSS, MUX A e buffer único
    AD1CON2 = 0x0000;
    AD1CON2bits.VCFG  = 0b000;          
    AD1CON2bits.CSCNA = 0;              
    AD1CON2bits.SMPI  = 0b0000;         
    AD1CON2bits.BUFM  = 0;              
    AD1CON2bits.ALTS  = 0;             

    //formato de 10 bits inteiros (0 a 1023) e disparo manual via SAMP
    AD1CON1 = 0x0000;
    AD1CON1bits.FORM   = 0b00;          
    AD1CON1bits.SSRC   = 0b000;         
    AD1CON1bits.ASAM   = 0;             
    AD1CON1bits.ADSIDL = 0;             

    //liga ADC
    AD1CON1bits.ADON = 1;
}

int16_t adc_read(uint8_t channel)
{
    uint32_t timeout;
    volatile uint16_t sample_delay;

    if (channel > ADC_MAX_CHANNEL) {
        return ADC_ERROR_INVALID_CHANNEL;
    }

    if (!AD1CON1bits.ADON) {
        return ADC_ERROR_NOT_ENABLED;
    }

    AD1CHSbits.CH0SA = channel;

    AD1CON1bits.DONE = 0; //limpa flag de conclusão

    //inicia amostragem
    AD1CON1bits.SAMP = 1;

    //aguarda tempo de aquisição do sinal
    for (sample_delay = 0; sample_delay < ADC_SAMPLE_TIME_CYCLES; sample_delay++) {
        //delay por software
    }

    AD1CON1bits.SAMP = 0;

    //aguarda o termino da conversao por polling no bit DONE
    timeout = ADC_TIMEOUT_LIMIT;
    while (!AD1CON1bits.DONE) {
        if (--timeout == 0) {
            return ADC_ERROR_TIMEOUT; /* Erro: limite de espera excedido */
        }
    }
    return (int16_t)ADC1BUF0;
}
