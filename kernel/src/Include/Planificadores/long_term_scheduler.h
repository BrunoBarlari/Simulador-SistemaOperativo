#ifndef LONG_TERM_SCHEDULER_H_
#define LONG_TERM_SCHEDULER_H_

#include <commons/log.h>
#include <commons/collections/queue.h>
#include "../kernel_config.h" // Para t_kernel_config y t_log
#include <semaphore.h>        // Para sem_t
#include "./Include/state_managment.h"
// Otros includes necesarios para colas, semáforos, etc.
#include "Include/kernel_structure.h"
// #include "../Include/Planificadores/state_management.h"
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include <unistd.h>
#include <string.h>
#include "Include/Communication/KernelConnections.h"
#include "../../utils/src/utils/utils.h" // Para op_code_t enum

// Estructura de argumentos para el hilo del planificador de largo plazo
typedef struct
{
    t_log *logger;
    t_kernel_config *kernel_config;
    sem_t *sem_lts_can_start;       // Semáforo para esperar el Enter
    sem_t *sem_lts_trigger;         // Semáforo para activar el LTS
    sem_t *sem_ready_process_count; // Semáforo para contar procesos en READY (STS)
    // Punteros a colas (NEW, SUSP_READY), mutexes y semáforos necesarios
    // Ejemplo:
    t_queue *new_queue;
    pthread_mutex_t *mutex_new_queue;
    sem_t *sem_process_in_new;

    t_queue *susp_ready_queue;
    pthread_mutex_t *mutex_susp_ready_queue;
    sem_t *sem_process_in_susp_ready;

    t_queue *ready_queue;
    pthread_mutex_t *mutex_ready_queue;
    sem_t *sem_ready_process_available;

    sem_t *sem_grado_multiprogramacion;
    bool *kernel_running_flag; // Para controlar el bucle del hilo

} lts_args_t;

void *long_term_scheduler_loop(void *args);

void post_sem_memory_space();
void wait_sem_memory_space();
int set_global_memory_space(bool space_available);
void post_sem_memory_free();

#endif /* LONG_TERM_SCHEDULER_H_ */