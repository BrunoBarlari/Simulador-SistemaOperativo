#ifndef SHORT_TERM_SCHEDULER_H_
#define SHORT_TERM_SCHEDULER_H_

#include <commons/log.h>
#include "../kernel_config.h" // Para t_kernel_config y t_log
// Otros includes necesarios

// Estructura de argumentos para el hilo del planificador de corto plazo
typedef struct
{
    t_log *logger;
    t_kernel_config *kernel_config;
    // Punteros a colas (READY, EXEC), mutexes y semáforos necesarios
    // Ejemplo:
    // t_queue* ready_queue;
    // pthread_mutex_t* mutex_ready_queue;
    // sem_t* sem_process_in_ready;
    // sem_t* sem_cpu_free;
    bool *kernel_running_flag; // Para controlar el bucle del hilo

} sts_args_t;

void *short_term_scheduler_loop(void *args);

#endif /* SHORT_TERM_SCHEDULER_H_ */