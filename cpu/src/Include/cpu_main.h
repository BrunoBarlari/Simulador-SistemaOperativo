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
    bool exit;
} t_cycle_process;

typedef struct
{
    uint32_t page_size;          // Tamaño de página
    uint32_t entries_per_table;  // Cantidad de entradas por tabla
    uint32_t levels_of_tables;   // Cantidad de niveles de tablas
} t_mem_params;

// Declaro t_mem_params como variable global
extern t_mem_params *mem_params;

// Declaro variables TLB como variables globales
// extern tlb_algoritmo_t tlb_algorithm;
// extern int tlb_max_entries;

// Semáforos para sincronización
extern sem_t sem_process_pid;
extern sem_t sem_process_interrupt_received;
extern sem_t sem_interrupt_attended;
extern sem_t sem_execute_process;
extern sem_t sem_process_recieved;

#endif
// CPU_MAIN_H