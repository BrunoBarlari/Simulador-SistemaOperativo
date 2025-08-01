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
    log_debug(logger, "STS: WAITING FOR SEMAPHORE");
    wait_free_cpus();
    log_debug(logger, "STS: YA ESPERO FOR SEMAPHORE");
    t_pcb *process_to_execute = pop_from_ready_queue();
    if (process_to_execute == NULL)
    {
        log_debug(logger, "STS: No hay procesos disponibles en READY para FIFO");
        return;
    }

    transition_state(process_to_execute, EXEC, logger);
    add_to_exec_queue(process_to_execute);
    CPUs_conectadas_t *cpu = find_free_cpu(logger);
    log_debug(logger, "Envio el proceso ID: %d a cpu", process_to_execute->pid);

    serialize_send_process(process_to_execute->pid, process_to_execute->pc, SEND_PROCESS, cpu->socket_dispatch); // No hay ninguna cpu conectada por lo que le pasa un NULL y tira exception
    log_debug(logger, "El proceso ID: %d está ejecutando en cpu", process_to_execute->pid);
}

/**
 * @brief Ejecuta un proceso usando el algoritmo SJF (Shortest Job First)
 * @param logger Logger para tracking
 */
static void execute_process_sjf(t_log *logger)
{
    wait_free_cpus();
    print_ready_queue_pids();
    t_pcb *process_to_execute = pop_smallest_cpu_time_from_ready_queue();

    if (process_to_execute == NULL)
    {
        log_debug(logger, "STS: No hay procesos disponibles en READY para SJF");
        return;
    }

    transition_state(process_to_execute, EXEC, logger); // este tira seg fault
    remove_from_ready_queue_by_pid(process_to_execute->pid);
    add_to_exec_queue(process_to_execute);
    CPUs_conectadas_t *cpu = find_free_cpu(logger);
    log_debug(logger, "El proceso ID: %d está ejecutando en cpu", process_to_execute->pid);

    // Le manda a la cpu, agarrar el tiempo

    clock_gettime(CLOCK_REALTIME, &process_to_execute->cpu_init_time);

    serialize_send_process(process_to_execute->pid, process_to_execute->pc, SEND_PROCESS, cpu->socket_dispatch);
    log_info(logger, "El proceso ID: %d se fue a cpu y se tomó la hora de salida a las %ld.%09ld segundos\n", process_to_execute->pid, process_to_execute->cpu_init_time.tv_sec, process_to_execute->cpu_init_time.tv_nsec);
}

/**
 * @brief Ejecuta un proceso usando el algoritmo SRT (Shortest Remaining Time)
 * @param logger Logger para tracking
 */
static void execute_process_srt(t_log *logger)
{
    // Esperar que se active cuando un proceso llega a la ready queue

    // trigger_sts_wait();
    printf("STS: Esperando actualización de la cola READY para SRT\n");

   
    print_ready_queue_updated_value();


    if (is_ready_queue_empty())
    {
        log_debug(logger, "STS: No hay procesos disponibles en READY para SRT");
        return;
    }

    // Obtener el proceso con menor tiempo estimado de la cola READY
    t_pcb *shortest_process = peek_smallest_cpu_time_from_ready_queue();
    if (shortest_process == NULL)
    {
        log_debug(logger, "STS: No se pudo obtener proceso con menor tiempo estimado");
        return;
    }

    // Verificar si hay CPUs libres
     printf("BUSCO CPU LIBREEEEEEE\n");
    CPUs_conectadas_t *free_cpu = find_free_cpu(logger);
    if (free_cpu != NULL)
    {
        // Hay CPU libre, ejecutar directamente
         printf("STS: CPU libre disponible para proceso PID: %d\n", shortest_process->pid);

        // wait_free_cpus();

        transition_state(shortest_process, EXEC, logger);
        remove_from_ready_queue_by_pid(shortest_process->pid);
        add_to_exec_queue(shortest_process);

        // Asignar CPU al proceso
        free_cpu->process_in_charge = shortest_process;

        // Registrar tiempo de inicio en CPU
        clock_gettime(CLOCK_REALTIME, &shortest_process->cpu_init_time);

        // Enviar proceso a CPU
        serialize_send_process(shortest_process->pid, shortest_process->pc, SEND_PROCESS, free_cpu->socket_dispatch);

        log_debug(logger, "El proceso ID: %d está ejecutando en CPU con SRT", shortest_process->pid);
    }
    else
    {
        // No hay CPUs libres, necesitamos evaluar desalojo
         printf("STS: No hay CPUs libres, evaluando desalojo para SRT\n");

        // Buscar CPU con proceso que tenga mayor tiempo restante que el shortest_process
        CPUs_conectadas_t *cpu_to_preempt = find_cpu_with_longest_remaining_time(logger, shortest_process->estimated_burst);

         

        if (cpu_to_preempt != NULL)
        {
            printf("ENCONTRE LA CPU A DESALOJARRRRRRRR\n");
            t_pcb *process_to_preempt = cpu_to_preempt->process_in_charge;

            // Enviar PID del proceso a desalojar a través del socket de interrupción
            if (send(cpu_to_preempt->socket_interrupt, &process_to_preempt->pid, sizeof(uint32_t), 0) == -1)
            {
                log_error(logger, "STS: Error al enviar interrupción para desalojo del proceso PID: %d", process_to_preempt->pid);
                printf("STS: Error al enviar interrupción para desalojo del proceso PID: %d\n", process_to_preempt->pid);
                // Volver a encolar el proceso si no se pudo enviar la interrupción
                transition_state(shortest_process, READY, logger);
                remove_from_exec_queue_by_pid(shortest_process->pid);
                return;
            }

            // Esperar a que la CPU complete correctamente el desalojo
            // printf("STS: Esperando confirmación de desalojo del proceso PID: %d", process_to_preempt->pid);
            wait_cpu_preemption_completed();
            log_info(logger, "## (%d) - Desalojado por algoritmo SJF/SRT", process_to_preempt->pid);

            // El proceso desalojado volverá a READY automáticamente cuando la CPU lo devuelva
            // y el nuevo proceso será ejecutado en la próxima iteración del planificador

            // Volver a encolar el proceso con menor tiempo para la próxima iteración
            transition_state(shortest_process, EXEC, logger);
            add_to_exec_queue(shortest_process);
            cpu_to_preempt->process_in_charge = shortest_process;
            struct timespec actual;

            clock_gettime(CLOCK_REALTIME, &actual);

            shortest_process->cpu_init_time = actual;

            serialize_send_process(shortest_process->pid, shortest_process->pc, SEND_PROCESS, cpu_to_preempt->socket_dispatch);

            log_debug(logger, "STS: Interrupción enviada para desalojar proceso PID: %d", process_to_preempt->pid);
        }
        else
        {
            // No hay procesos que puedan ser desalojados, volver a encolar
            // si no hay proceso que pueda ser desalojado, este proceso no deberia volver a preguntar hasta que se haga un

            log_debug(logger, "STS: No hay procesos que puedan ser desalojados para SRT");
            printf("STS: No hay procesos que puedan ser desalojados para SRT\n");
        }
    }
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

    log_debug(logger, "STS: Iniciado con algoritmo: %s", algoritmo_corto_plazo);

    while (*(actual_args->kernel_running_flag))
    {
        print_ready_queue_updated_value();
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

    log_debug(logger, "STS: Finalizando planificador de corto plazo");
    return NULL;
}