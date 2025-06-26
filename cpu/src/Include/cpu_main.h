#ifndef CPU_MAIN_H
#define CPU_MAIN_H

#include "utils/utils.h"

typedef struct
{
    uint32_t PID;
    uint32_t PC;
    uint32_t socket_memoria;
    uint32_t socket_dispatch;
    uint32_t socket_interrupt;
    t_log *logger;
    bool interrupt_received;
} t_cycle_process;


extern sem_t sem_process_pid;
extern sem_t sem_process_interrupt_received;
extern sem_t sem_interrupt_attended;

#endif
// CPU_MAIN_H