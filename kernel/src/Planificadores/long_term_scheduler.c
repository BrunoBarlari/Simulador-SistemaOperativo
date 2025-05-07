#include "../Include/Planificadores/long_term_scheduler.h" // Cambiado de FIFO_LargoPlazo.h
#include "../Include/kernel_structure.h"
// #include "../Include/Planificadores/state_management.h"
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>
#include <unistd.h>
#include <string.h>

void *long_term_scheduler_loop(void *void_args)
{
    lts_args_t *actual_args = (lts_args_t *)void_args;
    t_log *logger = actual_args->logger;
    t_kernel_config *config = actual_args->kernel_config;
    char *algoritmo_ingreso_a_ready = config->ALGORITMO_INGRESO_A_READY;

    log_info(logger, "LTS: Hilo iniciado. Esperando señal (Enter) para comenzar la planificación...");
    sem_wait(actual_args->sem_lts_can_start); // Espera la señal del Enter
    log_info(logger, "LTS: Señal recibida. Iniciando planificación de Largo Plazo.");
    log_debug(logger, "LTS: Verificando kernel_running_flag antes del while: %s", *(actual_args->kernel_running_flag) ? "true" : "false");

    // TODO: Arreglar, no entra al while
    while (*(actual_args->kernel_running_flag)) // Usa el flag pasado por argumentos
    {
        log_debug(logger, "LTS: Nuevo ciclo de planificación largo plazo. Con planificador %s", algoritmo_ingreso_a_ready);
        // Aquí iría la lógica que tenías antes, adaptada para usar actual_args->...
        // Por ejemplo, actual_args->new_queue, actual_args->mutex_new_queue, etc.

        // Ejemplo de cómo usarías los campos de actual_args:
        // pthread_mutex_lock(actual_args->mutex_new_queue);
        // if (!queue_is_empty(actual_args->new_queue)) {
        //     // ...
        // }
        // pthread_mutex_unlock(actual_args->mutex_new_queue);

        // Simulación de trabajo o espera

        // Espera 1 segundo (eliminar o ajustar según tu lógica real)
        log_debug(logger, "LTS: Fin de ciclo de planificación.");

        /* Comentando el switch anterior para que compiles y puedas probar el semáforo
        switch () // Necesitas una variable para el switch, basada en el algoritmo
        {
            case FIFO: // Esto debería ser una comparación de strings, ej: if (strcmp(algoritmo_cola_new, "FIFO") == 0)
                //semaforo que le pregunto a la memoria si tengo espacio o no en orden de llegada
                //if hay espacio lo agrego a ready(con el mutex implementado adentro)
                //else quedo en new hasta que se finalice un proceso y si se agregan procesos nuevos, quedan esperando en new
                //cuando finaliza un proceso ejecuto normal
                break;

            case PMCP: // ej: if (strcmp(algoritmo_cola_new, "PMCP") == 0)
                break;
        }
        */
    }

    log_info(logger, "LTS: Hilo finalizando.");
    return NULL;
}
