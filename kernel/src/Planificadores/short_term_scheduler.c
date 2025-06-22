#include "../Include/Planificadores/short_term_scheduler.h"

// ========== Helper Functions ==========

static bool should_continue_scheduling(bool *kernel_running_flag, t_log *logger)
{
    if (!(*kernel_running_flag))
    {
        log_debug(logger, "STS: kernel_running_flag es false después de sem_wait. Finalizando.");
        return false;
    }
    return true;
}

static void execute_process_on_cpu(t_pcb *process, t_log *logger)
{
    transition_state(process, EXEC, logger);

    // TODO: semaforo que espera a que se libere alguna cpu en caso de que estén todas ocupadas (ver bien cuando va [proceso bloqueado o terminado])
    CPUs_conectadas_t *cpu = find_free_cpu();

    log_debug(logger, "El proceso ID: %d está ejecutando en cpu", process->pid);
    serialize_send_process(process->pid, process->pc, SEND_PROCESS, cpu->socket_dispatch);
    log_debug(logger, "El proceso ID: %d está volvió de cpu y hago algo", process->pid);
}

static bool handle_fifo_scheduling(t_log *logger)
{
    t_pcb *process_to_execute = pop_from_ready_queue();
    execute_process_on_cpu(process_to_execute, logger);
    return true;
}

static bool handle_sjf_scheduling(t_log *logger)
{
    t_pcb *process_to_execute = peek_smallest_process_from_ready_queue();
    execute_process_on_cpu(process_to_execute, logger);
    return true;
}

static bool handle_srt_scheduling(t_log *logger)
{
    // SRT algorithm implementation pending
    (void)logger; // Suppress unused parameter warning
    return false;
}

static bool dispatch_ready_process(const char *scheduling_algorithm, t_log *logger)
{
    if (!is_ready_queue_empty())
    {
        log_debug(logger, "STS: Verificando cola READY con algoritmo: %s.", scheduling_algorithm);

        if (strcmp(scheduling_algorithm, "FIFO") == 0)
        {
            return handle_fifo_scheduling(logger);
        }
        else if (strcmp(scheduling_algorithm, "SJF") == 0)
        {
            return handle_sjf_scheduling(logger);
        }
        else if (strcmp(scheduling_algorithm, "SRT") == 0)
        {
            return handle_srt_scheduling(logger);
        }
        else
        {
            log_error(logger, "STS: Algoritmo de planificación no reconocido: %s", scheduling_algorithm);
            return false;
        }
    }
    else
    {
        log_debug(logger, "No hay elementos en READY");
        return false;
    }
}

static void initialize_scheduler_context(sts_args_t *args, t_log **logger,
                                         t_kernel_config **config, char **scheduling_algorithm)
{
    *logger = args->logger;
    *config = args->kernel_config;
    *scheduling_algorithm = (*config)->ALGORITMO_CORTO_PLAZO;
}

// ========== Main Scheduler Function ==========

void *short_term_scheduler_loop(void *void_args)
{
    sts_args_t *scheduler_args = (sts_args_t *)void_args;
    t_log *logger;
    t_kernel_config *config;
    char *scheduling_algorithm;

    // Initialize scheduler context
    initialize_scheduler_context(scheduler_args, &logger, &config, &scheduling_algorithm);

    // Initialize connection sockets (preserved for future use)
    int cpu_dispatch_socket = get_cpu_dispatch_socket();
    int cpu_interrupt_socket = get_cpu_interrupt_socket();
    int io_socket = get_io_socket();
    int mem_socket = get_mem_socket();

    // Suppress unused variable warnings for sockets not yet used in current implementation
    (void)cpu_dispatch_socket;
    (void)cpu_interrupt_socket;
    (void)io_socket;
    (void)mem_socket;

    while (*(scheduler_args->kernel_running_flag))
    {

        trigger_sts_wait();

        if (!should_continue_scheduling(scheduler_args->kernel_running_flag, logger))
        {
            break;
        }

        log_debug(logger, "STS: Activación recibida. Intentando admitir procesos desde NEW...");

        // Attempt to dispatch a process from READY queue
        dispatch_ready_process(scheduling_algorithm, logger);
    }

    return NULL;
}