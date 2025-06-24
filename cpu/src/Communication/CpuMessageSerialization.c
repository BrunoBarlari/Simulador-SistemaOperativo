#include "Include/Communication/CpuMessageSerialization.h"
#include "Include/Instrucitions_process/cycle_process.h"

int deserialize_process(struct t_cycle_process *process_context)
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
    memcpy(&(process_context->PID), paquete->buffer->stream, sizeof(uint32_t));
    memcpy(&(process_context->PC), paquete->buffer->stream + sizeof(uint32_t), sizeof(uint32_t));

    log_debug(process_context->logger, "PID recibido: %d - PC recibido: %d", process_context->PID, process_context->PC);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int serialize_send_inst_request(struct t_cycle_process *process_context)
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

int deserialize_mem_instruction(struct t_cycle_process *process_context)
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
        inst_noop(process_context->logger);
        break;

    case WRITE:
    {
        uint32_t write_address, write_data_size;
        memcpy(&write_address, stream, sizeof(uint32_t));
        memcpy(&write_data_size, stream + sizeof(uint32_t), sizeof(uint32_t));
        char *write_data = malloc(write_data_size);
        memcpy(write_data, stream + 2 * sizeof(uint32_t), write_data_size);
        inst_write(write_address, write_data, process_context->logger);
        free(write_data);
        break;
    }

    case READ:
    {
        uint32_t read_address, read_size;
        memcpy(&read_address, stream, sizeof(uint32_t));
        memcpy(&read_size, stream + sizeof(uint32_t), sizeof(uint32_t));
        inst_read(read_address, read_size, process_context->logger);
        break;
    }

    case GOTO:
    {
        uint32_t goto_PC;
        memcpy(&goto_PC, stream, sizeof(uint32_t));
        inst_goto(goto_PC, process_context->logger);
        break;
    }

    case IO_INSTRUCTION:
    {
        uint32_t device_size, time;
        memcpy(&device_size, stream, sizeof(uint32_t));
        char *device_name = malloc(device_size);
        memcpy(device_name, stream + sizeof(uint32_t), device_size);
        memcpy(&time, stream + sizeof(uint32_t) + device_size, sizeof(uint32_t));
        inst_io(device_name, time, process_context->logger);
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
        inst_init_proc(file_path, file_size, process_context->logger);
        free(file_path);
        break;
    }

    case DUMP_MEMORY:
        inst_dump_memory(process_context->logger);
        break;

    case EXIT_INSTRUCTION:
        inst_exit(process_context->logger);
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

    log_debug(logger, "INIT_PROC serializado y enviado a memoria: path='%s', size=%d", path, size);

    return EXIT_SUCCESS;
}
// t_proceso_cpu* deserialize_process(int socket_conection, t_log *logger)
// {
//     // paquete
//     t_paquete *paquete = malloc(sizeof(t_paquete));
//     paquete->buffer = malloc(sizeof(t_buffer_V2));

//     recv(socket_conection, &(paquete->op_code), sizeof(op_code_t), 0);

//     if(paquete->op_code != KERNEL) {
//         log_error(logger, "Error: el op_code recibido no es CPU_PROCESO");
//         free(paquete->buffer);
//         free(paquete);
//         return -1;
//     }

//     recv(socket_conection, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);

//     // stream
//     paquete->buffer->stream = malloc(paquete->buffer->stream_size);
//     recv(socket_conection, paquete->buffer->stream, paquete->buffer->stream_size, 0);

//     // mostrar el mensaje
//     t_proceso_cpu proceso_recibido = malloc(paquete->buffer->stream_size + 1);
//     memcpy(proceso_recibido->PID, paquete->buffer->stream, sizeof(uint32_t));
//     memcpy(proceso_recibido->PC, paquete->buffer->stream + sizeof(uint32_t), sizeof(uint32_t));

//     log_debug(logger, "PID recibido: %d - PC recibido: %d", proceso_recibido->PID, proceso_recibido->PC);

//     free(paquete->buffer->stream);
//     free(paquete->buffer);
//     free(paquete);

//     return proceso_recibido;
// }

// void* deserialize_instruction()
// {
//     recv();
//     switch (instruccion)
//     {
//     case NOOP:

//         break;

//     case WRITE:
//         deserialize_write();
//         ///
//         write();

//         break;

//     case READ:
//         deserialize_read();
//         break;

//     case GOTO:
//         deserialize_goto();
//         break;

//     case IO:
//         deserialize_io();
//         break;

//     case INIT_PROC:
//         break;

//     case DUMP_MEMORY:
//         break;

//     case EXIT:
//         break;

//     default:

//         log_error(logger, "Error: instruccion no reconocida");
//         break;
//     }

// }