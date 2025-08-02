#include "Include/cpu_init.h"


t_log * log_cpu_create(int cpu_id, int log_level) {
    char *log_name = malloc(20 * sizeof(char));
    sprintf(log_name, "../Cpu_%d.log", cpu_id);
    t_log *logger = log_create(log_name, "CPU", 1, log_level);
    free(log_name);
    return logger;
}

void * initialize_semaphores() {
    sem_init(&sem_interrupt_attended, 0, 0);
    sem_init(&sem_process_pid, 0, 1);
    sem_init(&sem_process_interrupt_received, 0, 1);
    return NULL;
}

void * initialize_process_context(t_cycle_process *process_context, int socket_dispatch, int socket_interrupt, int socket_memoria, t_log *logger) {
    process_context->socket_dispatch = socket_dispatch;
    process_context->socket_interrupt = socket_interrupt;
    process_context->socket_memoria = socket_memoria;
    // Inicializar PID y PC
    process_context->PID = -1;
    process_context->PC = 0;
    process_context->logger = logger;
    process_context->interrupt_received = false;
    process_context->process_returned = false; // Inicializo la variable de salida
    process_context->conection_failed = false;

    return NULL;
}

void * initialize_cache_params(int max_entries, int page_size, const char* algoritmo, t_log *logger) {
    cache_init(max_entries, page_size, algoritmo);
    log_debug(logger, "Caché inicializada con %d entradas, tamaño de página %d y algoritmo %s",
             max_entries, page_size, algoritmo);
    return NULL;
}

int handshake_with_dispatch(int cpu_id, t_cycle_process *process_context) {
    op_code_t hand_shake_dispatch = HANDSHAKEDISPATCH;
    send(process_context->socket_dispatch, &hand_shake_dispatch, sizeof(op_code_t), 0);
    send(process_context->socket_dispatch, &cpu_id, sizeof(uint32_t), 0);
    log_debug(process_context->logger, "HandShake de dispatch e ID enviados");
    return EXIT_SUCCESS;
}

int handshake_with_interrupt(int cpu_id, t_cycle_process *process_context) {
    op_code_t hand_shake_interrupt = HANDSHAKEINTERRUPT;
    send(process_context->socket_interrupt, &hand_shake_interrupt, sizeof(op_code_t), 0);
    send(process_context->socket_interrupt, &cpu_id, sizeof(uint32_t), 0);
    log_debug(process_context->logger, "HandShake de interrupt e ID enviados");
    return EXIT_SUCCESS;
}


int  handshake_with_memory(t_cycle_process *process_context) {
    op_code_t hand_shake_memoria = HANDSHAKEMEMORIA;
    send(process_context->socket_memoria, &hand_shake_memoria, sizeof(op_code_t), 0);
    log_debug(process_context->logger, "HandShake a memoria enviado");
    // Recibir los parámetros de memoria
    op_code_t mem_params_op_code = MEM_PARAMETERS;
    send(process_context->socket_memoria, &mem_params_op_code, sizeof(op_code_t), 0);
    log_debug(process_context->logger, "Enviando solicitud de parámetros de memoria");
    mem_params = malloc(sizeof(t_mem_params));
    if (deserialize_mem_params(process_context) != EXIT_SUCCESS) {
        log_error(process_context->logger, "Error al deserializar los parámetros de memoria");
        free(mem_params);
        return EXIT_FAILURE;
    }
    log_debug(process_context->logger, "Parámetros de memoria recibidos: page_size=%d, entries_per_table=%d, levels_of_tables=%d",
              mem_params->page_size, mem_params->entries_per_table, mem_params->levels_of_tables);

    return EXIT_SUCCESS;
}

int validate_arguments(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Error: Debe especificar el ID de la CPU como argumento.\n");
        return EXIT_FAILURE;
    }
    // Valido si es un INT mayor a 0
    if (atoi(argv[1]) <= 0) {
        fprintf(stderr, "Error: El ID de la CPU debe ser un entero positivo.\n");
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}

// int throw_threads(t_cycle_process *process_context) {
//     pthread_t process_thread;
//     pthread_t interrupt_thread;

//     // Lanzo el hilo de recepción de procesos
//     if (pthread_create(&process_thread, NULL, wait_process, (void *)process_context) != 0) {
//         log_error(process_context->logger, "Error al crear el hilo de recepción de procesos.");
//         return EXIT_FAILURE;
//     }

//     // Lanzo el hilo de interrupciones
//     if (pthread_create(&interrupt_thread, NULL, wait_interrupt, (void *)process_context) != 0) {
//         log_error(process_context->logger, "Error al crear el hilo de interrupciones.");
//         return EXIT_FAILURE;
//     }
    

//     pthread_detach(process_thread);
//     pthread_detach(interrupt_thread);

//     return EXIT_SUCCESS;
// }
