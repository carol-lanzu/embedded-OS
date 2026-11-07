#ifndef ESTUFA_H
#define ESTUFA_H

#include <stdint.h>
#include <stdbool.h>
#include "types.h"
#include "sync.h"
#include "message.h"
#include "adc.h"
#include "pwm.h"
#include "uart.h"
#include "mem.h"

#define ESTUFA_ADC_CHANNEL          5       

#define TEMP_MIN_IDEAL              12      
#define TEMP_MAX_IDEAL              22      
#define TEMP_ALERTA_MODERADO        28     
#define TEMP_CRITICA                36      
#define TEMP_MAX_ESCALA             50      

#define ESTUFA_PWM_FREQ             1000    // 1 kHz 

#define ESTUFA_SAMPLE_DELAY_MS      30      // Delay para alternancia Round-Robin 

// Codigos de mensagens para a fila m_queue 
#define MSG_TEMP_NORMAL             'N'     
#define MSG_TEMP_WARM               'W'      
#define MSG_TEMP_CRITICAL           'C'      

//ESTRUTURA DE STATUS COMPARTILHADO (Protegida por Mutex)
typedef struct {
    uint16_t adc_raw;           //0 a 1023
    uint8_t  temp_celsius;       
    uint8_t  pwm_duty;          //(0 a 100%) 
    uint8_t  ultimo_monitor;     
    uint8_t  alerta_critico;    // 1 se alarme critico ativo, 0 caso normal 
} estufa_status_t;

extern estufa_status_t *p_status_estufa;   
extern mutex_t         mutex_status;      
extern sem_t           sem_adc_done;     // Semaforo de conclusao de ciclo ADC 
extern sem_t           sem_alerta;       // Semaforo de disparo para TaskAlertaCritico 
extern m_queue_t       fila_alertas;      
extern pwm_driver_t    driver_pwm;        
 
void estufa_init(void);

//Tarefas do RTOS 
void TaskMonitorA(void);         
void TaskMonitorB(void);         
void TaskGerente(void);         
void TaskAlertaCritico(void);   

#endif 
