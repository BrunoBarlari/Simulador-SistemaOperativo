#include "../Include/Planificadores/long_term_scheduler.h"

// ========== Helper Functions ==========

static bool should_continue_scheduling(bool *kernel_running_flag, t_log *logger)
{
    if (!(*kernel_running_flag))
    {
        log_debug(logger, "LTS: kernel_running_flag es false después de sem_wait. Finalizando.");
        return false;
    }
    return true;
}

static bool request_memory_space_for_process(t_pcb *process, t_log *logger)
{
    serialize_ask_for_space(process->size, ASK_FOR_SPACE, get_mem_socket());
    wait_sem_memory_space();

    // TODO: FIAJRNOS QUE ESTO ANDE BIEN CON MEMORIA

    return get_global_memory_space();
}

static void admit_process_to_ready(t_pcb *process, t_log *logger, const char *algorithm_name)
{
    log_debug(logger, "LTS: %s (NEW) - Proceso PID: %d admitido. Moviendo a READY.",
              algorithm_name, process->pid);

    transition_state(process, READY, logger);
    add_to_ready_queue(process);

    log_debug(logger, "LTS: %s (NEW) - Proceso PID: %d movido a READY y sem_ready_process_count incrementado.",
              algorithm_name, process->pid);
}

static void handle_insufficient_memory(t_pcb *process, t_log *logger, const char *algorithm_name)
{
    log_debug(logger, "LTS: %s (NEW) - No hay espacio en memoria para el proceso PID: %d. Esperando.",
              algorithm_name, process->pid);
    wait_sem_memory_free();
}

static bool try_admit_process_fifo(t_log *logger)
{
    t_pcb *process_to_check = peek_from_new_queue();

    log_debug(logger, "LTS: FIFO (NEW) - Verificando proceso PID: %d con tamaño %i",
              process_to_check->pid, process_to_check->size);

    if (request_memory_space_for_process(process_to_check, logger))
    {
        t_pcb *process_to_admit = (t_pcb *)pop_from_new_queue();
        admit_process_to_ready(process_to_admit, logger, "FIFO");
        return true;
    }
    else
    {
        handle_insufficient_memory(process_to_check, logger, "FIFO");
        return false;
    }
}

static bool try_admit_process_pmcp(t_log *logger)
{
    log_debug(logger, "LTS: PMCP (NEW) - Algoritmo seleccionado. Lógica de admisión pendiente de implementación detallada.");

    t_pcb *process_to_check = peek_smallest_process_from_new_queue();

    // TODO!: Esta serializando mal o lo estamos deserializando mal del otro lado
    if (request_memory_space_for_process(process_to_check, logger))
    {
        t_pcb *process_to_admit = (t_pcb *)pop_smallest_process_from_new_queue();
        admit_process_to_ready(process_to_admit, logger, "PMCP");
        return true;
    }
    else
    {
        handle_insufficient_memory(process_to_check, logger, "PMCP");
        return false;
    }
}

static bool handle_new_queue_admission(const char *admission_algorithm, t_log *logger)
{
    if (!new_is_empty())
    {
        log_debug(logger, "LTS: Verificando cola NEW con algoritmo: %s.", admission_algorithm);

        if (strcmp(admission_algorithm, "FIFO") == 0)
        {
            return try_admit_process_fifo(logger);
        }
        else if (strcmp(admission_algorithm, "PMCP") == 0)
        {
            return try_admit_process_pmcp(logger);
        }
        else
        {
            log_error(logger, "LTS: Algoritmo de ingreso a READY desde NEW no reconocido: %s",
                      admission_algorithm);
            return false;
        }
    }
    else
    {
        log_debug(logger, "No hay elementos en NEW");
        return false;
    }
}

static bool handle_suspended_ready_queue(t_log *logger)
{
    if (!susp_ready_is_empty())
    {
        // hace algo suponemos que ejecuta el mts
        return false; // No admission from NEW when SUSP_READY has processes
    }
    return true; // Can proceed with NEW queue processing
}

static void handle_successful_admission(t_log *logger)
{
    log_debug(logger, "LTS: Proceso admitido desde NEW. Re-activando LTS para posible admisión adicional.");
    trigger_lts_post();
}

static void initialize_scheduler_context(lts_args_t *args, t_log **logger,
                                         t_kernel_config **config, char **admission_algorithm)
{
    *logger = args->logger;
    *config = args->kernel_config;
    *admission_algorithm = (*config)->ALGORITMO_INGRESO_A_READY;
}

static void wait_for_startup_signal(lts_args_t *args, t_log *logger)
{
    log_debug(logger, "LTS: Hilo iniciado. Esperando señal (Enter) para comenzar la planificación...");
    sem_wait(args->sem_lts_can_start);
    log_debug(logger, "LTS: Señal de inicio recibida. Iniciando planificación de Largo Plazo.");
}

// ========== Main Scheduler Function ========== //

void *long_term_scheduler_loop(void *void_args)
{
    lts_args_t *scheduler_args = (lts_args_t *)void_args;
    t_log *logger;
    t_kernel_config *config;
    char *admission_algorithm;

    initialize_scheduler_context(scheduler_args, &logger, &config, &admission_algorithm);
    wait_for_startup_signal(scheduler_args, logger);

    while (*(scheduler_args->kernel_running_flag))
    {

        trigger_lts_wait(); // Espera una señal para actuar

        if (!should_continue_scheduling(scheduler_args->kernel_running_flag, logger))
        {
            break;
        }

        log_debug(logger, "LTS: Activación recibida. Intentando admitir procesos desde NEW...");

        bool process_admitted_this_cycle = false;

        // First check if we can process NEW queue (SUSP_READY must be empty)
        if (handle_suspended_ready_queue(logger))
        {
            // Try to admit a process from NEW queue
            process_admitted_this_cycle = handle_new_queue_admission(admission_algorithm, logger);

            // If we successfully admitted a process, trigger another cycle
            if (process_admitted_this_cycle)
            {
                handle_successful_admission(logger);
            }
        }
    }

    log_debug(logger, "LTS: Hilo finalizando.");
    return NULL;
}
