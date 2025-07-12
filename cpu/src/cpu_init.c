#include "Include/cpu_init.h"


t_log * log_cpu_create(int cpu_id, int log_level) {
    char *log_name = malloc(20 * sizeof(char));
    sprintf(log_name, "Cpu_%d.log", cpu_id);
    t_log *logger = log_create(log_name, "CPU", 1, log_level);
    free(log_name);
    return logger;
}

void * initialize_semaphores() {
    sem_init(&sem_interrupt_attended, 0, 0);
    sem_init(&sem_process_pid, 0, 1);
    sem_init(&sem_process_interrupt_received, 0, 1);
    sem_init(&sem_execute_process, 0, 1);
    sem_init(&sem_process_recieved, 0, 0);
    return NULL;
}

void * initialize_process_context(t_cycle_process *process_context, int socket_dispatch, int socket_interrupt, t_log *logger) {
    process_context->socket_dispatch = socket_dispatch;
    process_context->socket_interrupt = socket_interrupt;
    process_context->PID = -1;
    process_context->PC = 0;
    process_context->logger = logger;
    process_context->interrupt_received = false;
    process_context->exit = false; // Inicializo la variable de salida
    process_context->conection_failed = false;

    return NULL;
}

int handshake_with_dispatch(int socket_dispatch, int cpu_id, t_cycle_process *process_context) {
    op_code_t hand_shake_dispatch = HANDSHAKEDISPATCH;
    send(socket_dispatch, &hand_shake_dispatch, sizeof(op_code_t), 0);
    send(socket_dispatch, &cpu_id, sizeof(uint32_t), 0);
    log_debug(process_context->logger, "HandShake de dispatch e ID enviados");
    return EXIT_SUCCESS;
}

int handshake_with_interrupt(int socket_interrupt, int cpu_id, t_cycle_process *process_context) {
    op_code_t hand_shake_interrupt = HANDSHAKEINTERRUPT;
    send(socket_interrupt, &hand_shake_interrupt, sizeof(op_code_t), 0);
    send(socket_interrupt, &cpu_id, sizeof(uint32_t), 0);
    log_debug(process_context->logger, "HandShake de interrupt e ID enviados");
    return EXIT_SUCCESS;
}


int handshake_with_memory(int socket_memoria, t_cycle_process *process_context) {
    op_code_t hand_shake_memoria = HANDSHAKEMEMORIA;
    send(socket_memoria, &hand_shake_memoria, sizeof(op_code_t), 0);
    log_debug(process_context->logger, "HandShake a memoria enviado");
    mem_params = malloc(sizeof(t_mem_params));
    if(deserialize_mem_params(process_context, mem_params) != EXIT_SUCCESS)
    {
        log_error(process_context->logger, "Error al deserializar los parámetros de memoria");
        process_context->conection_failed = true;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}