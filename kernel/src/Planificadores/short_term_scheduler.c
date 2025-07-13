#include "../Include/Planificadores/short_term_scheduler.h"

// ================================================================================
// FUNCIONES AUXILIARES PRIVADAS
// ================================================================================

/**
 * @brief Ejecuta un proceso usando el algoritmo FIFO
 * @param logger Logger para tracking
 */
static void execute_process_fifo(t_log *logger)
{
    log_info(logger, "STS: WAITING FOR SEMAPHORE");
    wait_free_cpus();
    log_info(logger, "STS: YA ESPERO FOR SEMAPHORE");
    t_pcb *process_to_execute = pop_from_ready_queue();
    if (process_to_execute == NULL)
    {
        log_debug(logger, "STS: No hay procesos disponibles en READY para FIFO");
        return;
    }

    transition_state(process_to_execute, EXEC, logger);
    add_to_exec_queue(process_to_execute);
    CPUs_conectadas_t *cpu = find_free_cpu(logger);
    log_info(logger, "Envio el proceso ID: %d a cpu", process_to_execute->pid);

    serialize_send_process(process_to_execute->pid, process_to_execute->pc, SEND_PROCESS, cpu->socket_dispatch); // No hay ninguna cpu conectada por lo que le pasa un NULL y tira exception
    log_info(logger, "El proceso ID: %d está ejecutando en cpu", process_to_execute->pid);
}

/**
 * @brief Ejecuta un proceso usando el algoritmo SJF (Shortest Job First)
 * @param logger Logger para tracking
 */
static void execute_process_sjf(t_log *logger)
{
    wait_free_cpus();
    t_pcb *process_to_execute = pop_smallest_cpu_time_from_ready_queue();
    if (process_to_execute == NULL)
    {
        log_debug(logger, "STS: No hay procesos disponibles en READY para SJF");
        return;
    }

    transition_state(process_to_execute, EXEC, logger); // este tira seg fault
    add_to_exec_queue(process_to_execute);
    CPUs_conectadas_t *cpu = find_free_cpu(logger);
    log_debug(logger, "El proceso ID: %d está ejecutando en cpu", process_to_execute->pid);

    // Le manda a la cpu, agarrar el tiempo
    // clock_gettime(CLOCK_MONOTONIC, &process_to_execute->cpu_init_time);
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &process_to_execute->cpu_init_time);

    long long cpu_start_time_ms = (process_to_execute->cpu_init_time.tv_sec * 1000LL) + (process_to_execute->cpu_init_time.tv_nsec / 1000000LL);
    printf("El tiempo de inicio de CPU es: %lld ms\n", cpu_start_time_ms);

    serialize_send_process(process_to_execute->pid, process_to_execute->pc, SEND_PROCESS, cpu->socket_dispatch);
    log_debug(logger, "El proceso ID: %d se fue a cpu y se tomó la hora de salida", process_to_execute->pid);
}

/**
 * @brief Ejecuta un proceso usando el algoritmo SRT (Shortest Remaining Time)
 * @param logger Logger para tracking
 */
static void execute_process_srt(t_log *logger)
{
    // Implementación pendiente para SRT
    // semaforo que se active cada vez que llega un proceso a ready/suspready
    // TODO: cambiar esta funcion a que devuelva la de menor rafaga de entre todos los procesos de todas las cpus
    log_debug(logger, "STS: Algoritmo SRT no implementado aún");
}

/**
 * @brief Selecciona y ejecuta el proceso según el algoritmo configurado
 * @param algoritmo_corto_plazo Algoritmo de planificación a usar
 * @param logger Logger para tracking
 */
static void process_ready_queue(const char *algoritmo_corto_plazo, t_log *logger)
{
    log_debug(logger, "STS: Verificando cola READY con algoritmo: %s.", algoritmo_corto_plazo);

    if (strcmp(algoritmo_corto_plazo, "FIFO") == 0)
    {
        execute_process_fifo(logger);
    }
    else if (strcmp(algoritmo_corto_plazo, "SJF") == 0)
    {
        execute_process_sjf(logger);
    }
    else if (strcmp(algoritmo_corto_plazo, "SRT") == 0)
    {
        execute_process_srt(logger);
    }
    else
    {
        log_error(logger, "STS: Algoritmo de planificación no reconocido: %s", algoritmo_corto_plazo);
    }
}

/**
 * @brief Verifica si el kernel debe continuar ejecutándose
 * @param kernel_running_flag Flag de ejecución del kernel
 * @param logger Logger para tracking
 * @return true si debe continuar, false si debe terminar
 */
static bool should_continue_execution(volatile bool *kernel_running_flag, t_log *logger)
{
    if (!(*kernel_running_flag))
    {
        log_debug(logger, "STS: kernel_running_flag es false después de sem_wait. Finalizando.");
        return false;
    }
    return true;
}

/**
 * @brief Inicializa las conexiones necesarias para el STS
 * @param logger Logger para tracking de inicialización
 */
static void initialize_sts_connections(t_log *logger)
{
    // Las conexiones se obtienen cuando se necesitan en las funciones específicas
    // Esta función se mantiene para futuras expansiones de inicialización
    log_debug(logger, "STS: Conexiones inicializadas correctamente");
}

// ================================================================================
// FUNCIÓN PRINCIPAL DEL PLANIFICADOR DE CORTO PLAZO
// ================================================================================

void *short_term_scheduler_loop(void *void_args)
{
    sts_args_t *actual_args = (sts_args_t *)void_args;
    t_log *logger = actual_args->logger;
    t_kernel_config *config = actual_args->kernel_config;
    char *algoritmo_corto_plazo = config->ALGORITMO_CORTO_PLAZO;

    initialize_sts_connections(logger);

    log_info(logger, "STS: Iniciado con algoritmo: %s", algoritmo_corto_plazo);

    while (*(actual_args->kernel_running_flag))
    {
        trigger_sts_wait();

        if (!should_continue_execution(actual_args->kernel_running_flag, logger))
        {
            break;
        }

        log_debug(logger, "STS: Activación recibida. Intentando admitir procesos desde NEW...");

        if (!is_ready_queue_empty())
        {
            process_ready_queue(algoritmo_corto_plazo, logger);
        }
        else
        {
            log_debug(logger, "No hay elementos en READY");
        }
    }

    log_info(logger, "STS: Finalizando planificador de corto plazo");
    return NULL;
}