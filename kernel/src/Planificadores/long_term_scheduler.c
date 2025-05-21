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
    char *algoritmo_ingreso_a_ready = config->ALGORITMO_INGRESO_A_READY; // Aunque ahora solo usaremos FIFO para NEW

    log_info(logger, "LTS: Hilo iniciado. Esperando señal (Enter) para comenzar la planificación...");
    sem_wait(actual_args->sem_lts_can_start); // Espera la señal del Enter
    log_info(logger, "LTS: Señal de inicio recibida. Iniciando planificación de Largo Plazo.");

    while (*(actual_args->kernel_running_flag))
    {

        trigger_lts_wait(); // Espera una señal para actuar

        if (!(*(actual_args->kernel_running_flag)))
        { // Doble chequeo por si el flag cambió mientras esperaba
            log_info(logger, "LTS: kernel_running_flag es false después de sem_wait. Finalizando.");
            break;
        }
        log_info(logger, "LTS: Activación recibida. Intentando admitir procesos desde NEW...");

        bool admitted_a_process_this_activation = false;

        mutex_lock_new();
        bool is_new_empty = new_is_empty();
        mutex_unlock_new();

        if (!is_new_empty)
        {
            log_info(logger, "LTS: Verificando cola NEW con algoritmo: %s.", algoritmo_ingreso_a_ready);

            if (strcmp(algoritmo_ingreso_a_ready, "FIFO") == 0)
            {
                mutex_lock_new();
                t_pcb *process_to_check_new = peek_from_new_queue();
                mutex_unlock_new();
                log_info(logger, "LTS: FIFO (NEW) - Verificando proceso PID: %d con tamaño %i", process_to_check_new->pid, process_to_check_new->size);

                // TODO: Implementar comunicación real con Memoria para verificar espacio. Mandandole el tamanio del proceso y op_code
                // bool memory_has_space_new_fifo = check_memory_space_for_process(process_to_check_new, actual_args->memory_socket, logger);

                bool memory_has_space_new_fifo = true; // Placeholder

                if (memory_has_space_new_fifo)
                {
                    mutex_lock_new();
                    t_pcb *process_to_ready_new = (t_pcb *)pop_from_new_queue();
                    mutex_unlock_new();
                    log_info(logger, "LTS: FIFO (NEW) - Proceso PID: %d admitido. Moviendo a READY.", process_to_ready_new->pid);

                    mutex_lock_ready();
                    transition_state(process_to_ready_new, READY, logger);
                    add_to_ready_queue(process_to_ready_new);
                    mutex_unlock_ready();

                    log_info(logger, "LTS: FIFO (NEW) - Proceso PID: %d movido a READY y sem_ready_process_count incrementado.", process_to_ready_new->pid);
                    admitted_a_process_this_activation = true;
                }
                else
                {
                    log_info(logger, "LTS: FIFO (NEW) - No hay espacio en memoria para el proceso PID: %d. Esperando.", process_to_check_new->pid);
                    // wait(se_libero_memoria)
                }
            }
            else if (strcmp(algoritmo_ingreso_a_ready, "PMCP") == 0)
            {
                log_info(logger, "LTS: PMCP (NEW) - Algoritmo seleccionado. Lógica de admisión pendiente de implementación detallada.");
                // No se intenta admitir ningún proceso bajo PMCP por ahora.
            }
            else
            {
                log_error(logger, "LTS: Algoritmo de ingreso a READY desde NEW no reconocido: %s", algoritmo_ingreso_a_ready);
            }
        }
        else
        {
            log_info(logger, "No hay elementos en NEW");
        }

        if (admitted_a_process_this_activation)
        {
            log_info(logger, "LTS: Proceso admitido desde NEW. Re-activando LTS para posible admisión adicional.");
            trigger_lts_post();
        }
    }

    log_info(logger, "LTS: Hilo finalizando.");
    return NULL;
}
