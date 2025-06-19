#include "../Include/Planificadores/short_term_scheduler.h"

void *short_term_scheduler_loop(void *void_args)
{
    int cpu_dispatch_socket = get_cpu_dispatch_socket();
    int cpu_interrupt_socket = get_cpu_interrupt_socket();
    int io_socket = get_io_socket();
    int mem_socket = get_mem_socket();

    sts_args_t *actual_args = (sts_args_t *)void_args;
    t_log *logger = actual_args->logger;
    t_kernel_config *config = actual_args->kernel_config;
    char *algoritmo_corto_plazo = config->ALGORITMO_CORTO_PLAZO; // Aunque ahora solo usaremos FIFO para NEW

    while (*(actual_args->kernel_running_flag))
    {
        trigger_sts_wait();

        if (!(*(actual_args->kernel_running_flag)))
        { // Doble chequeo por si el flag cambió mientras esperaba
            log_info(logger, "STS: kernel_running_flag es false después de sem_wait. Finalizando.");
            break;
        }
        log_info(logger, "STS: Activación recibida. Intentando admitir procesos desde NEW...");

        mutex_lock_ready();
        bool is_ready_empty = is_ready_queue_empty();
        mutex_unlock_ready();

        if (!is_ready_empty)
        {
            log_info(logger, "STS: Verificando cola READY con algoritmo: %s.", algoritmo_corto_plazo);

            if (strcmp(algoritmo_corto_plazo, "FIFO") == 0)
            {
                t_pcb *process_to_execute = pop_from_ready_queue();

                transition_state(process_to_execute, EXEC, logger);
                //TODO: semaforo que espera a que se libere alguna cpu en caso de que estén todas ocupadas (ver bien cuando va [proceso bloqueado o terminado])
                CPUs_conectadas_t *cpu = find_free_cpu();
                log_info(logger, "El proceso ID: %d está ejecutando en cpu", process_to_execute->pid);

                serialize_send_process(process_to_execute->pid, process_to_execute->pc, SEND_PROCESS, cpu->socket_dispatch);
                log_info(logger, "El proceso ID: %d está volvió de cpu y hago algo", process_to_execute->pid);
            }
            else if (strcmp(algoritmo_corto_plazo, "SJF") == 0)
            {
                t_pcb *process_to_execute = //elegir la de rafaga más corta de la cola de ready;

                transition_state(process_to_execute, EXEC, logger);
                //TODO: semaforo que espera a que se libere alguna cpu en caso de que estén todas ocupadas (ver bien cuando va [proceso bloqueado o terminado])
                CPUs_conectadas_t *cpu = find_free_cpu();
                log_info(logger, "El proceso ID: %d está ejecutando en cpu", process_to_execute->pid);

                serialize_send_process(process_to_execute->pid, process_to_execute->pc, SEND_PROCESS, cpu->socket_dispatch);
                log_info(logger, "El proceso ID: %d está volvió de cpu y hago algo", process_to_execute->pid);

            }

            else if (strcmp(algoritmo_corto_plazo, "SRT") == 0)
            {
            }
        }
        else
        {
            log_info(logger, "No hay elementos en READY");
        }
    }
}