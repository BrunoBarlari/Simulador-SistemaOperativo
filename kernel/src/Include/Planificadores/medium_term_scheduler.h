#ifndef MEDIUM_TERM_SCHEDULER_H_
#define MEDIUM_TERM_SCHEDULER_H_

#include <commons/log.h>
#include "../kernel_config.h" // Para t_kernel_config y t_log
// Otros includes necesarios

// Estructura de argumentos para el hilo del planificador de mediano plazo
typedef struct
{
    t_log *logger;
    t_kernel_config *kernel_config;
    // Punteros a colas (BLOCKED, SUSP_BLOCKED, SUSP_READY), mutexes y semáforos necesarios
    // Ejemplo:
    // t_queue* blocked_queue;
    // pthread_mutex_t* mutex_blocked_queue;
    // sem_t* sem_process_suspended;
    bool *kernel_running_flag; // Para controlar el bucle del hilo
} mts_args_t;

void *medium_term_scheduler_loop(void *args);

#endif /* MEDIUM_TERM_SCHEDULER_H_ */