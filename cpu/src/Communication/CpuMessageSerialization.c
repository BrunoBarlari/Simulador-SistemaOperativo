#include "Include/Communication/CpuMessageSerialization.h"


int deserialize_process(t_cycle_process *process_context)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer_V2));

    // Recibir op_code
    ssize_t bytes = recv(process_context->socket_dispatch, &(paquete->op_code), sizeof(op_code_t), 0);
    if (bytes <= 0)
    {
        log_error(process_context->logger, "Error al recibir op_code o conexión cerrada");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    if (paquete->op_code != SEND_PROCESS)
    {
        log_error(process_context->logger, "Error: el op_code recibido no es SEND_PROCESS");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir tamaño del stream
    bytes = recv(process_context->socket_dispatch, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0)
    {
        log_error(process_context->logger, "Error al recibir stream_size o conexión cerrada");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir stream
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    bytes = recv(process_context->socket_dispatch, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0)
    {
        log_error(process_context->logger, "Error al recibir stream o conexión cerrada");
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Deserializar PID y PC
    sem_wait(&sem_execute_process);
    sem_wait(&sem_process_pid);
    memcpy(&(process_context->PID), paquete->buffer->stream, sizeof(uint32_t));
    sem_post(&sem_process_pid);
    memcpy(&(process_context->PC), paquete->buffer->stream + sizeof(uint32_t), sizeof(uint32_t));

    log_info(process_context->logger, "PID recibido: %d - PC recibido: %d", process_context->PID, process_context->PC);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

//Deserialización de parámetros de memoria [Tamaño Pagina, Cantidad entradas, Cantidad de niveles de tablas]
int deserialize_mem_params(t_cycle_process *process_context) 
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete) return EXIT_FAILURE;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer) { free(paquete); return EXIT_FAILURE; }

    // Recibir el op_code
    ssize_t bytes = recv(process_context->socket_memoria, &(paquete->op_code), sizeof(op_code_t), 0);
    if (bytes <= 0) {
        log_error(process_context->logger, "Error al recibir op_code de memoria o conexión cerrada");
        free(paquete->buffer); free(paquete);
        return EXIT_FAILURE;
    }
    // Validar que el op_code sea MEM_PARAMETERS
    if (paquete->op_code != MEM_PARAMETERS) {
        log_error(process_context->logger, "Error: el op_code recibido no es MEM_PARAMETERS (%d)", paquete->op_code);
        free(paquete->buffer); free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir el tamaño del stream
    bytes = recv(process_context->socket_memoria, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0) {
        log_error(process_context->logger, "Error al recibir stream_size de memoria o conexión cerrada");
        free(paquete->buffer); 
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir el stream
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream) { free(paquete->buffer); free(paquete); return EXIT_FAILURE; }
    bytes = recv(process_context->socket_memoria, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0) {
        log_error(process_context->logger, "Error al recibir stream de memoria o conexión cerrada");
        free(paquete->buffer->stream); free(paquete->buffer); free(paquete);
        return EXIT_FAILURE;
    }

    // Deserializar los parámetros de memoria
    uint8_t *stream = (uint8_t *)paquete->buffer->stream;
    memcpy(&(mem_params->page_size), stream, sizeof(uint32_t));
    memcpy(&(mem_params->entries_per_table), stream + sizeof(uint32_t), sizeof(uint32_t));
    memcpy(&(mem_params->levels_of_tables), stream + 2 * sizeof(uint32_t), sizeof(uint32_t));

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
    return EXIT_SUCCESS;
}


int serialize_send_inst_request(t_cycle_process *process_context)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;

    paquete->op_code = INST_REQUEST;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar el proceso (PID y PC)
    paquete->buffer->stream_size = sizeof(uint32_t) * 2;
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    memcpy(paquete->buffer->stream, &(process_context->PID), sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), &(process_context->PC), sizeof(uint32_t));

    // Enviar op_code
    if (send(process_context->socket_memoria, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar tamaño del stream
    if (send(process_context->socket_memoria, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar stream
    if (send(process_context->socket_memoria, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int deserialize_mem_instruction(t_cycle_process *process_context)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir el op_code
    ssize_t bytes = recv(process_context->socket_memoria, &(paquete->op_code), sizeof(op_code_t), 0);
    if (bytes <= 0)
    {
        log_error(process_context->logger, "Error al recibir op_code de memoria o conexión cerrada");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Validar que el op_code sea una instrucción válida
    if (paquete->op_code < NOOP || paquete->op_code > EXIT_INSTRUCTION)
    {
        log_error(process_context->logger, "Error: el op_code recibido no es una instrucción válida (%d)", paquete->op_code);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir el tamaño del stream
    bytes = recv(process_context->socket_memoria, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    if (bytes <= 0)
    {
        log_error(process_context->logger, "Error al recibir stream_size de memoria o conexión cerrada");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Recibir el stream
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    bytes = recv(process_context->socket_memoria, paquete->buffer->stream, paquete->buffer->stream_size, 0);
    if (bytes <= 0)
    {
        log_error(process_context->logger, "Error al recibir stream de memoria o conexión cerrada");
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Deserializar y ejecutar la instrucción según el op_code
    uint8_t *stream = (uint8_t *)paquete->buffer->stream;
    switch (paquete->op_code)
    {
    case NOOP:
        inst_noop(process_context);
        break;

    case WRITE:
    {
        uint32_t write_address, write_data_size;
        memcpy(&write_address, stream, sizeof(uint32_t));
        memcpy(&write_data_size, stream + sizeof(uint32_t), sizeof(uint32_t));
        char *write_data = malloc(write_data_size);
        memcpy(write_data, stream + 2 * sizeof(uint32_t), write_data_size);
        inst_write(write_address, write_data, process_context);
        free(write_data);
        break;
    }

    case READ:
    {
        uint32_t read_address, read_size;
        memcpy(&read_address, stream, sizeof(uint32_t));
        memcpy(&read_size, stream + sizeof(uint32_t), sizeof(uint32_t));
        inst_read(read_address, read_size, process_context);
        break;
    }

    case GOTO:
    {
        uint32_t goto_PC;
        memcpy(&goto_PC, stream, sizeof(uint32_t));
        inst_goto(goto_PC, process_context);
        break;
    }

    case IO_INSTRUCTION:
    {
        uint32_t device_size, time;
        memcpy(&device_size, stream, sizeof(uint32_t));
        char *device_name = malloc(device_size);
        memcpy(device_name, stream + sizeof(uint32_t), device_size);
        memcpy(&time, stream + sizeof(uint32_t) + device_size, sizeof(uint32_t));
        inst_io(device_name, time, process_context);
        free(device_name);
        break;
    }

    case INIT_PROC:
    {
        uint32_t path_size, file_size;
        memcpy(&path_size, stream, sizeof(uint32_t));
        char *file_path = malloc(path_size);
        memcpy(file_path, stream + sizeof(uint32_t), path_size);
        memcpy(&file_size, stream + sizeof(uint32_t) + path_size, sizeof(uint32_t));
        inst_init_proc(file_path, file_size, process_context);
        free(file_path);
        break;
    }

    case DUMP_MEMORY:
        inst_dump_memory(process_context);
        break;

    case EXIT_INSTRUCTION:
        inst_exit(process_context);
        break;

    default:
        log_error(process_context->logger, "Instrucción no reconocida: %d", paquete->op_code);
        break;
    }

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int serialize_init_proc(int socket_memoria, char *path, int size, t_log *logger)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;
    paquete->op_code = SYS_INIT_PROC;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    uint32_t path_size = strlen(path) + 1; // +1 para el terminador nulo
    paquete->buffer->stream_size = sizeof(uint32_t) + path_size + sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar: [path_size][path][size]
    uint32_t offset = 0;
    memcpy(paquete->buffer->stream + offset, &path_size, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, path, path_size);
    offset += path_size;
    memcpy(paquete->buffer->stream + offset, &size, sizeof(uint32_t));

    // Enviar op_code
    if (send(socket_memoria, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar tamaño del stream
    if (send(socket_memoria, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar stream
    if (send(socket_memoria, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    log_info(logger, "INIT_PROC serializado y enviado a memoria: path='%s', size=%d", path, size);

    return EXIT_SUCCESS;
}

int serialize_io_instruction(t_cycle_process *process_context, char *device, uint32_t time)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;
    paquete->op_code = SYS_IO;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    uint32_t device_size = strlen(device) + 1; // +1 para el terminador nulo
    paquete->buffer->stream_size = sizeof(uint32_t) + sizeof(uint32_t) + device_size + sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar: [pid][device_size][device][time]
    uint32_t offset = 0;
    memcpy(paquete->buffer->stream + offset, &(process_context->PID), sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, &device_size, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, device, device_size);
    offset += device_size;
    memcpy(paquete->buffer->stream + offset, &time, sizeof(uint32_t));

    // Enviar op_code
    if (send(process_context->socket_dispatch, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar tamaño del stream
    if (send(process_context->socket_dispatch, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar stream
    if (send(process_context->socket_dispatch, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    log_info(process_context->logger, "IO_INSTRUCTION serializado y enviado a memoria: device='%s', time=%d", device, time);

    return EXIT_SUCCESS;
}

int send_dump_memory(t_cycle_process *process_context)
{
    op_code_t op_code = SYS_DUMP_MEMORY;
    if (send(process_context->socket_dispatch, &op_code, sizeof(op_code_t), 0) == -1)
    {
        log_error(process_context->logger, "SEND_DUMP_MEMORY: Error al enviar SYS_DUMP_MEMORY a CPU");
        return EXIT_FAILURE;
    }
    if (send(process_context->socket_dispatch, &process_context->PID, sizeof(uint32_t), 0) == -1)
    {
        log_error(process_context->logger, "SEND_DUMP_MEMORY: Error al enviar PID a CPU");
        return EXIT_FAILURE;
    }
    log_info(process_context->logger, "DUMP_MEMORY_CPU enviado a CPU");
    return EXIT_SUCCESS;
}

int send_exit(t_cycle_process *process_context)
{
    op_code_t op_code = SYS_EXIT;
    if (send(process_context->socket_dispatch, &op_code, sizeof(op_code_t), 0) == -1)
    {
        log_error(process_context->logger, "SEND_EXIT: Error al enviar EXIT_INSTRUCTION a CPU");
        return EXIT_FAILURE;
    }
    if (send(process_context->socket_dispatch, &(process_context->PID), sizeof(uint32_t), 0) == -1)
    {
        log_error(process_context->logger, "SEND_EXIT: Error al enviar PID a CPU");
        return EXIT_FAILURE;
    }
    log_info(process_context->logger, "EXIT_INSTRUCTION enviado a memoria");
    return EXIT_SUCCESS;
}

void serialize_mmu_request(t_mmu_request* req, void** buffer, uint32_t* size) {
    *size = sizeof(uint32_t) * (2 + req->levels); // pid + levels + entries
    *buffer = malloc(*size);

    uint32_t offset = 0;
    memcpy(*buffer + offset, &req->pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(*buffer + offset, &req->levels, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    for (uint32_t i = 0; i < req->levels; i++) {
        memcpy(*buffer + offset, &req->entries[i], sizeof(uint32_t));
        offset += sizeof(uint32_t);
    }
}
// Deserialización de parámetros de memoria [Tamaño Pagina, Cantidad entradas, Cantidad de niveles de tablas]
// int deserialize_mem_params(t_cycle_process *process_context, t_mem_params *mem_params)
// {
//     t_paquete *paquete = malloc(sizeof(t_paquete));
//     if (!paquete)
//         return EXIT_FAILURE;
//     paquete->buffer = malloc(sizeof(t_buffer_V2));
//     if (!paquete->buffer)
//     {
//         free(paquete);
//         return EXIT_FAILURE;
//     }

//     // Recibir el op_code
//     ssize_t bytes = recv(process_context->socket_memoria, &(paquete->op_code), sizeof(op_code_t), 0);
//     if (bytes <= 0)
//     {
//         log_error(process_context->logger, "Error al recibir op_code de memoria o conexión cerrada");
//         free(paquete->buffer);
//         free(paquete);
//         return EXIT_FAILURE;
//     }

//     // Validar que el op_code sea MEM_PARAMETERS
//     if (paquete->op_code != MEM_PARAMETERS)
//     {
//         log_error(process_context->logger, "Error: el op_code recibido no es MEM_PARAMETERS");
//         free(paquete->buffer);
//         free(paquete);
//         return EXIT_FAILURE;
//     }

//     // Recibir el tamaño del stream
//     bytes = recv(process_context->socket_memoria, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
//     if (bytes <= 0)
//     {
//         log_error(process_context->logger, "Error al recibir stream_size de memoria o conexión cerrada");
//         free(paquete->buffer);
//         free(paquete);
//         return EXIT_FAILURE;
//     }

//     // Recibir el stream
//     paquete->buffer->stream = malloc(paquete->buffer->stream_size);
//     if (!paquete->buffer->stream)
//     {
//         free(paquete->buffer);
//         free(paquete);
//         return EXIT_FAILURE;
//     }
//     bytes = recv(process_context->socket_memoria, paquete->buffer->stream, paquete->buffer->stream_size, 0);
//     if (bytes <= 0)
//     {
//         log_error(process_context->logger, "Error al recibir stream de memoria o conexión cerrada");
//         free(paquete->buffer->stream);
//         free(paquete->buffer);
//         free(paquete);
//         return EXIT_FAILURE;
//     }

//     // Deserializar los parámetros de memoria
//     uint8_t *stream = (uint8_t *)paquete->buffer->stream;
//     memcpy(&(mem_params->page_size), stream, sizeof(uint32_t));
//     memcpy(&(mem_params->entries_per_table), stream + sizeof(uint32_t), sizeof(uint32_t));
//     memcpy(&(mem_params->levels_of_tables), stream + 2 * sizeof(uint32_t), sizeof(uint32_t));
//     log_info(process_context->logger, "Parámetros de memoria recibidos: page_size=%d, entries_per_table=%d, levels_of_tables=%d",
//              mem_params->page_size, mem_params->entries_per_table, mem_params->levels_of_tables);
//     free(paquete->buffer->stream);
//     free(paquete->buffer);
//     free(paquete);
//     return EXIT_SUCCESS;
// }
