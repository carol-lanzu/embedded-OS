#include <builtins.h>

#include "scheduler.h"
#include "os_config.h"
#include "types.h"
#include "kernel.h"

extern queue_t ReadyQueue;
extern uint8_t task_running;
extern uint16_t *task_running_tos;


uint8_t scheduler()
{
#if DEFAULT_SCHEDULER == RR_SCHEDULER
    return rr_scheduler();
#else
    return prior_scheduler();
#endif    
}

uint8_t rr_scheduler()
{
    uint8_t next_task = task_running, idle_count = 0;
    
    do {
        //next_task = (next_task+1) % ReadyQueue.queue_size;
        next_task = __builtin_modsd(next_task+1, ReadyQueue.queue_size);
        
        if (ReadyQueue.tasks[next_task].task_func == idle) {
            idle_count++;
            if (idle_count >= 2) {
                return 0;
            }
        }
        
    } while (ReadyQueue.tasks[next_task].task_state != READY ||
             ReadyQueue.tasks[next_task].task_func == idle);
    
    return next_task;
}

uint8_t prior_scheduler()
{
    uint8_t max_prior = 0;
    uint8_t found = 0;
    uint8_t next_task = 0;
    uint8_t i;

    //encontrar a maior prioridade entre todas as tarefas de usuario em READY
    for (i = 0; i < ReadyQueue.queue_size; i++) {
        if (ReadyQueue.tasks[i].task_func != idle &&
            ReadyQueue.tasks[i].task_state == READY) {
            
            if (!found || ReadyQueue.tasks[i].task_prior > max_prior) {
                max_prior = ReadyQueue.tasks[i].task_prior;
                found = 1;
            }
        }
    }

    if (!found) {
        return 0; //retorna idle
    }

    //selecao por Round-Robin entre as tarefas READY de maior prioridade.
    for (i = 1; i <= ReadyQueue.queue_size; i++) {
#if defined(__XC16__) || defined(__dsPIC30F__) || defined(__dsPIC33F__) || defined(__dsPIC33E__)
        uint8_t candidate = (uint8_t)__builtin_modsd(task_running + i, ReadyQueue.queue_size); //rota��o circular da fila
#else
        uint8_t candidate = (uint8_t)((task_running + i) % ReadyQueue.queue_size);
#endif

        if (candidate != 0 &&
            ReadyQueue.tasks[candidate].task_func != idle &&
            ReadyQueue.tasks[candidate].task_state == READY &&
            ReadyQueue.tasks[candidate].task_prior == max_prior) {
            next_task = candidate;
            break;
        }
    }

    return next_task;
}
