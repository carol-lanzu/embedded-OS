/**
 * ============================================================================
 * @file    main.c
 * @brief   Ponto de Entrada da Aplicacao: Mini Estufa Inteligente de Skincare
 * @details Inicializa o kernel AdidOS, configura a aplicacao integrada da Estufa
 *          e registra as 4 tarefas de validacao da Parte 2 do trabalho:
 *          - TaskMonitorA     (Prioridade MEDIA = 5) -> Round-Robin
 *          - TaskMonitorB     (Prioridade MEDIA = 5) -> Round-Robin
 *          - TaskGerente      (Prioridade BAIXA = 1) -> Consumo de fila / Mutex
 *          - TaskAlertaCritico(Prioridade ALTA  = 10)-> Heranca de Prioridade (PIP)
 * ============================================================================
 */

#include "kernel.h"
#include "estufa.h"

int main(void)
{
    os_config();

    estufa_init();

    create_task(TaskMonitorA,      PRIORITY_MED);
    create_task(TaskMonitorB,      PRIORITY_MED);
    create_task(TaskGerente,       PRIORITY_LOW);
    create_task(TaskAlertaCritico, PRIORITY_HIGH);

    //dispara o escalonador preemptivo baseado em prioridades
    os_start_scheduler();

    //loop de seguranca caso o escalonador retorne
    while (1);

    return 0;
}
