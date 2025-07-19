#include "../Include/Planificadores/long_term_scheduler.h"

// ================================================================================
// FUNCIONES AUXILIARES PRIVADAS
// ================================================================================

/**
 * @brief Intenta admitir un proceso desde NEW usando algoritmo FIFO
 * @param logger Logger para tracking de operaciones
 * @return true si se admitió un proceso, false en caso contrario
 */
static bool try_admit_process_fifo_from_new(t_log *logger)
{
    t_pcb *process_to_check = peek_from_new_queue();
    if (process_to_check == NULL)
    {
        return false;
    }

    log_debug(logger, "LTS: FIFO (NEW) - Verificando proceso PID: %d con tamaño %i",
              process_to_check->pid, process_to_check->size);

    // Solicitar espacio en memoria
    serialize_ask_for_space(process_to_check->pid, process_to_check->size, get_mem_socket(), ASK_FOR_SPACE);

    if (deserialize_recv_ask_for_space(get_mem_socket()))
    {
        set_global_memory_space(true);
    }
    else
    {
        set_global_memory_space(false);
    }

    // Esperar respuesta de memoria

    bool memory_available = get_global_memory_space();

    if (memory_available)
    {
        t_pcb *process_to_admit = pop_from_new_queue();
        log_debug(logger, "LTS: FIFO (NEW) - Proceso PID: %d admitido. Moviendo a READY.",
                  process_to_admit->pid);

        remove_from_new_queue_by_pid(process_to_admit->pid);         
        transition_state(process_to_admit, READY, logger);
        add_to_ready_queue(process_to_admit);
        serialize_send_pseudocode(INIT_PROC_MEM, process_to_admit->pid, process_to_admit->pseudocode_file,process_to_admit->size, get_mem_socket());
        trigger_sts_post();

        log_debug(logger, "LTS: FIFO (NEW) - Proceso PID: %d movido a READY.",
                  process_to_admit->pid);
        return true;
    }
    else
    {
        log_debug(logger, "LTS: FIFO (NEW) - No hay espacio en memoria para el proceso PID: %d. Esperando.",
                  process_to_check->pid);
        wait_sem_memory_space();
        return false;
    }
}

/**
 * @brief Intenta admitir un proceso desde NEW usando algoritmo PMCP
 * @param logger Logger para tracking de operaciones
 * @return true si se admitió un proceso, false en caso contrario
 */
static bool try_admit_process_pmcp_from_new(t_log *logger)
{
    t_pcb *process_to_check = peek_smallest_process_from_new_queue();
    if (process_to_check == NULL)
    {
        return false;
    }

    log_debug(logger, "LTS: PMCP (NEW) - Verificando proceso PID: %d con tamaño %i",
              process_to_check->pid, process_to_check->size);

    serialize_ask_for_space(process_to_check->size, ASK_FOR_SPACE, get_mem_socket(),ASK_FOR_SPACE);

    if (deserialize_recv_ask_for_space(get_mem_socket()))
    {
        set_global_memory_space(true);
    }
    else
    {
        set_global_memory_space(false);
    }

    bool memory_available = get_global_memory_space();

    if (memory_available)
    {
        t_pcb *process_to_admit = pop_smallest_process_from_new_queue();
        log_debug(logger, "LTS: PMCP (NEW) - Proceso PID: %d admitido. Moviendo a READY.",
                  process_to_admit->pid);

        remove_from_new_queue_by_pid(process_to_admit->pid);
        transition_state(process_to_admit, READY, logger);
        add_to_ready_queue(process_to_admit);
        serialize_send_pseudocode(INIT_PROC_MEM, process_to_admit->pid, process_to_admit->pseudocode_file,process_to_admit->size, get_mem_socket());
        trigger_sts_post();

        log_debug(logger, "LTS: PMCP (NEW) - Proceso PID: %d movido a READY.",
                  process_to_admit->pid);
        return true;
    }
    else
    {
        log_debug(logger, "LTS: PMCP (NEW) - No hay espacio en memoria para el proceso PID: %d. Esperando.",
                  process_to_check->pid);
        wait_sem_memory_space();
        return false;
    }
}

/**
 * @brief Procesa la cola NEW según el algoritmo configurado
 * @param algoritmo_ingreso Algoritmo de admisión configurado
 * @param logger Logger para tracking de operaciones
 * @return true si se admitió un proceso, false en caso contrario
 */
static bool process_new_queue(const char *algoritmo_ingreso, t_log *logger)
{
    if (new_is_empty())
    {
        log_debug(logger, "LTS: No hay elementos en NEW");
        return false;
    }

    log_debug(logger, "LTS: Verificando cola NEW con algoritmo: %s.", algoritmo_ingreso);

    if (strcmp(algoritmo_ingreso, "FIFO") == 0)
    {
        return try_admit_process_fifo_from_new(logger);
    }
    else if (strcmp(algoritmo_ingreso, "PMCP") == 0)
    {
        return try_admit_process_pmcp_from_new(logger);
    }
    else
    {
        log_error(logger, "LTS: Algoritmo de ingreso a READY desde NEW no reconocido: %s",
                  algoritmo_ingreso);
        return false;
    }
}

/**
 * @brief Procesa la cola SUSP_READY (pendiente de implementación)
 * @param logger Logger para tracking de operaciones
 * @return true si se procesó algo, false en caso contrario
 */

static bool try_admit_process_fifo_from_susp_ready(t_log *logger)
{
    printf("[DEBUG] LTS: FIFO (SUSP_READY) - Verificando cola SUSP_READY\n");
    t_pcb *process_to_check = peek_from_susp_ready_queue();
    if (process_to_check == NULL)
    {
        return false;
    }

    log_info(logger, "LTS: FIFO (SUSP_READY) - Verificando proceso PID: %d con tamaño %i",
              process_to_check->pid, process_to_check->size);

    // Solicitar espacio en memoria
    printf("socket a memoria",get_mem_socket());
    serialize_ask_for_space(process_to_check->pid, process_to_check->size, get_mem_socket(),DES_SUSP_PROCESS);
    printf("[DEBUG] LTS: FIFO (SUSP_READY) - Enviando solicitud de espacio en memoria para PID: %d\n", process_to_check->pid);
    
    if (deserialize_recv_ask_for_space(get_mem_socket()))
    {
        set_global_memory_space_susp(true);
    }
    else
    {
        set_global_memory_space_susp(false);
    }

    bool memory_available = get_global_memory_space_susp();

    printf("[DEBUG] LTS: FIFO (SUSP_READY) - Espacio en memoria disponible: %s\n", memory_available ? "Sí" : "No");

    if (memory_available)
    {
        t_pcb *process_to_admit = pop_from_susp_ready_queue();
        log_debug(logger, "LTS: FIFO (SUSP_READY) - Proceso PID: %d admitido. Moviendo a READY.",
                  process_to_admit->pid);

        transition_state(process_to_admit, READY, logger);
        add_to_ready_queue(process_to_admit);
        trigger_sts_post();

        log_debug(logger, "LTS: FIFO (SUSP_READY) - Proceso PID: %d movido a READY.",
                  process_to_admit->pid);
        return true;
    }
    else
    {
        log_debug(logger, "LTS: FIFO (SUSP_READY) - No hay espacio en memoria para el proceso PID: %d. Esperando.",
                  process_to_check->pid);
        wait_sem_memory_space();
        return false;
    }
}

static bool try_admit_process_pmcp_from_susp_ready(t_log *logger)
{
    t_pcb *process_to_check = peek_smallest_process_from_susp_ready_queue();
    if (process_to_check == NULL)
    {
        return false;
    }

    log_debug(logger, "LTS: PMCP (SUSP_READY) - Verificando proceso PID: %d con tamaño %i",
              process_to_check->pid, process_to_check->size);

    serialize_ask_for_space(process_to_check->pid, process_to_check->size, get_mem_socket(),DES_SUSP_PROCESS);

    if (deserialize_recv_ask_for_space(get_mem_socket()))
    {
        set_global_memory_space_susp(true);
    }
    else
    {
        set_global_memory_space_susp(false);
    }

    bool memory_available = get_global_memory_space_susp();

    if (memory_available)
    {
        t_pcb *process_to_admit = pop_smallest_process_from_susp_ready_queue();
        log_debug(logger, "LTS: PMCP (SUSP_READY) - Proceso PID: %d admitido. Moviendo a READY.",
                  process_to_admit->pid);

        transition_state(process_to_admit, READY, logger);
        add_to_ready_queue(process_to_admit);
        trigger_sts_post();

        log_debug(logger, "LTS: PMCP (SUSP_READY) - Proceso PID: %d movido a READY.",
                  process_to_admit->pid);
        return true;
    }
    else
    {
        log_debug(logger, "LTS: PMCP (SUSP_READY) - No hay espacio en memoria para el proceso PID: %d. Esperando.",
                  process_to_check->pid);
        wait_sem_memory_space();
        return false;
    }
}

static bool process_suspended_ready_queue(const char *algoritmo, t_log *logger)
{
    if (susp_ready_is_empty())
    {
        log_debug(logger, "LTS: No hay elementos en SUSP_READY");
        return false;
    }

    log_debug(logger, "LTS: Verificando cola SUSP_READY con algoritmo: %s.", algoritmo);

    if (strcmp(algoritmo, "FIFO") == 0)
    {
        return try_admit_process_fifo_from_susp_ready(logger);
    }
    else if (strcmp(algoritmo, "PMCP") == 0)
    {
        return try_admit_process_pmcp_from_susp_ready(logger);
    }
    else
    {
        log_error(logger, "LTS: Algoritmo de ingreso a READY desde SUSP_READY no reconocido: %s",
                  algoritmo);
        return false;
    }
}

/**
 * @brief Realiza un ciclo de admisión de procesos
 * @param config Configuración del kernel
 * @param logger Logger para tracking de operaciones
 * @return true si se admitió al menos un proceso, false en caso contrario
 */
static bool perform_admission_cycle(t_kernel_config *config, t_log *logger)
{
    bool admitted_process = false;

    // Prioridad 1: Procesar SUSP_READY si no está vacía
    if (!susp_ready_is_empty())
    {
        admitted_process = process_suspended_ready_queue(config->ALGORITMO_INGRESO_A_READY, logger);
    }
    else
    {
        // Prioridad 2: Procesar NEW si no está vacía
        admitted_process = process_new_queue(config->ALGORITMO_INGRESO_A_READY, logger);
    }

    return admitted_process;
}

// ================================================================================
// FUNCIÓN PRINCIPAL DEL PLANIFICADOR DE LARGO PLAZO
// ================================================================================

void *long_term_scheduler_loop(void *void_args)
{
    lts_args_t *args = (lts_args_t *)void_args;
    t_log *logger = args->logger;
    t_kernel_config *config = args->kernel_config;

    log_debug(logger, "LTS: Hilo iniciado. Esperando señal (Enter) para comenzar la planificación...");

    // Esperar señal de inicio
    sem_wait(args->sem_lts_can_start);
    log_debug(logger, "LTS: Señal de inicio recibida. Iniciando planificación de Largo Plazo.");

    // Bucle principal del planificador
    while (*(args->kernel_running_flag))
    {
        // Esperar activación del planificador
        trigger_lts_wait();

        // Verificar si el kernel sigue ejecutándose
        if (!(*(args->kernel_running_flag)))
        {
            log_debug(logger, "LTS: kernel_running_flag es false después de sem_wait. Finalizando.");
            break;
        }

        log_debug(logger, "LTS: Activación recibida. Intentando admitir procesos...");

        // Realizar ciclo de admisión
        bool admitted_process = perform_admission_cycle(config, logger);

        // Si se admitió un proceso, reactivar el LTS para posible admisión adicional
        if (admitted_process)
        {
            log_debug(logger, "LTS: Proceso admitido. Re-activando LTS para posible admisión adicional.");
            trigger_lts_post();
        }
    }

    log_debug(logger, "LTS: Hilo finalizando.");
    return NULL;
}