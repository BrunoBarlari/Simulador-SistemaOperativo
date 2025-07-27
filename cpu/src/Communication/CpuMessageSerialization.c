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
    sem_wait(&sem_process_pid);
    memcpy(&(process_context->PID), paquete->buffer->stream, sizeof(uint32_t));
    sem_post(&sem_process_pid);
    memcpy(&(process_context->PC), paquete->buffer->stream + sizeof(uint32_t), sizeof(uint32_t));

    log_info(process_context->logger, "PID recibido: %d - PC recibido: %d", process_context->PID, process_context->PC);

    process_context->process_returned = false;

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

// Serializacion intruccion write

int serialize_write_to_mem(t_cycle_process *process_context, uint32_t write_address, uint32_t write_data_size, char *write_data)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;

    paquete->op_code = WRITE;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar PID, write_address y write_data_size
    paquete->buffer->stream_size = sizeof(uint32_t) * 3 + write_data_size;
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    //Serializar PID, write_address y write_data_size

    memcpy(paquete->buffer->stream, &process_context->PID, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), &write_address, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t), &write_data_size, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + 3 * sizeof(uint32_t), write_data, write_data_size);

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

    log_debug(process_context->logger, "Instrucción WRITE enviada: PID=%d, write_address=%d, write_data_size=%d", 
              process_context->PID, write_address, write_data_size);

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

    log_debug(process_context->logger, "Instrucción de solicitud enviada: PID=%d, PC=%d", process_context->PID, process_context->PC);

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
    // Validar tamaño stream, si es 0 no recibirlo
    if (paquete->buffer->stream_size == 0) {
        log_debug(process_context->logger, "Instrucción sin datos (stream_size = 0)");
        paquete->buffer->stream = NULL;
    }
    else{
        paquete->buffer->stream = malloc(paquete->buffer->stream_size);
        if (!paquete->buffer->stream) { free(paquete->buffer); free(paquete); return EXIT_FAILURE; }
        bytes = recv(process_context->socket_memoria, paquete->buffer->stream, paquete->buffer->stream_size, 0);
        if (bytes <= 0) {
            log_error(process_context->logger, "Error al recibir stream de memoria o conexión cerrada");
            free(paquete->buffer->stream); free(paquete->buffer); free(paquete);
            return EXIT_FAILURE;
        }
    }

    log_debug(process_context->logger, "Instrucción recibida: %d, tamaño del stream: %d", paquete->op_code, paquete->buffer->stream_size);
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


int serialize_init_proc(int socket_dispach, char *path, int size, t_log *logger)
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
    if (send(socket_dispach, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar tamaño del stream
    if (send(socket_dispach, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar stream
    if (send(socket_dispach, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    log_info(logger, "INIT_PROC serializado y enviado al dispach: path='%s', size=%d", path, size);

    return EXIT_SUCCESS;
}

int serialize_mmu_request(uint32_t* entradas, uint32_t niveles, t_cycle_process* process_context) {
    // Serializa y envía el request MMU, espera y recibe el marco
    uint32_t size = sizeof(uint32_t) + sizeof(uint32_t) * niveles; // PID + entries
    void* buffer = malloc(size);
    if (!buffer) {
        log_error(process_context->logger, "Fallo al reservar memoria para MMU request");
        return -1;
    }

    uint32_t offset = 0;
    memcpy(buffer + offset, &process_context->PID, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer + offset, entradas, sizeof(uint32_t) * niveles);

    op_code_t op = MMU_ADDRESS_TRANSLATION;

    // Enviar op_code
    if (send(process_context->socket_memoria, &op, sizeof(op_code_t), 0) <= 0) {
        log_error(process_context->logger, "Fallo al enviar op_code a Memoria");
        free(buffer);
        return -1;
    }

    // Enviar tamaño del stream
    if (send(process_context->socket_memoria, &size, sizeof(uint32_t), 0) <= 0) {
        log_error(process_context->logger, "Fallo al enviar tamaño del mensaje a Memoria");
        free(buffer);
        return -1;
    }

    // Enviar payload serializado
    if (send(process_context->socket_memoria, buffer, size, 0) <= 0) {
        log_error(process_context->logger, "Fallo al enviar payload a Memoria");
        free(buffer);
        return -1;
    }

    free(buffer);

    // Recibir respuesta (marco)
    uint32_t marco;
    int bytes = recv(process_context->socket_memoria, &marco, sizeof(uint32_t), MSG_WAITALL);
    if (bytes <= 0) {
        log_error(process_context->logger, "Fallo al recibir marco desde Memoria");
        return -1;
    }

    return (int)marco;
}

int serialize_read_page_from_mem(t_cycle_process *process_context, uint32_t page_number, uint32_t page_size)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;

    paquete->op_code = READ;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar PID, page_number y page_size
    paquete->buffer->stream_size = sizeof(uint32_t) * 3;
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    memcpy(paquete->buffer->stream, &(process_context->PID), sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), &page_number, sizeof(uint32_t));
    memcpy(paquete->buffer->stream + 2 * sizeof(uint32_t), &page_size, sizeof(uint32_t));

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

    log_debug(process_context->logger, "Instrucción READ enviada: PID=%d, page_number=%d, page_size=%d", 
              process_context->PID, page_number, page_size);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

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
    // Envio PC
    if (send(process_context->socket_dispatch,&(process_context->PC), sizeof(uint32_t), 0) == -1)
    {
        log_error(process_context->logger, "Error al enviar PC a memoria");
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    process_context->process_returned = true; // Marcar que el proceso ha sido enviado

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
    if (send_process_to_kernel(process_context) == EXIT_FAILURE) {
        log_error(process_context->logger, "SEND_DUMP_MEMORY: Error al enviar PID y PC a CPU");
        return EXIT_FAILURE;
    }
    log_debug(process_context->logger, "SEND_DUMP_MEMORY: PID=%d, PC=%d", process_context->PID, process_context->PC);
    log_debug(process_context->logger, "DUMP_MEMORY_CPU enviado a CPU");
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
    log_debug(process_context->logger, "EXIT_INSTRUCTION enviado al kernel");
    return EXIT_SUCCESS;
}

int send_process_to_kernel(t_cycle_process *process_context) {
    //Envio PID del proceso
    if(send(process_context->socket_dispatch, &(process_context->PID), sizeof(uint32_t), 0) == -1) {
        log_error(process_context->logger, "Error al enviar PID a Kernel");
        return EXIT_FAILURE;
    }
    //Envio PC del proceso
    if(send(process_context->socket_dispatch, &(process_context->PC), sizeof(uint32_t), 0) == -1) {
        log_error(process_context->logger, "Error al enviar PC a Kernel");
        return EXIT_FAILURE;
    }  
    process_context->process_returned = true;
    return EXIT_SUCCESS;
}


int send_write_to_mem(t_cycle_process *process_context, uint32_t write_address, uint32_t write_data_size, char *write_data)
{
    if (serialize_write_to_mem(process_context, write_address, write_data_size, write_data) != EXIT_SUCCESS)
    {
        log_error(process_context->logger, "Error al serializar WRITE a memoria");
        return EXIT_FAILURE;
    }
    log_debug(process_context->logger, "WRITE serializado y enviado: PID=%d, write_address=%d, write_data_size=%d", 
              process_context->PID, write_address, write_data_size);
    // Esperar respuesta de memoria (op_code y stream_size)
    op_code_t response_op_code;
    ssize_t bytes = recv(process_context->socket_memoria, &response_op_code, sizeof(op_code_t), 0);
    if (bytes <= 0)
    {
        log_error(process_context->logger, "Error al recibir respuesta de memoria o conexión cerrada");
        return EXIT_FAILURE;
    }
    if (response_op_code != WRITE_OK)
    {
        log_error(process_context->logger, "Error: respuesta de memoria no es WRITE_OK (%d)", response_op_code);
        return EXIT_FAILURE;
    }
    else
    {
        log_debug(process_context->logger, "Respuesta de memoria recibida: WRITE_OK");
    }
    
    return EXIT_SUCCESS;
}

int receive_page_content(t_cycle_process *process_context, uint32_t page_size, char **page_content)
{
    // Recibir opcode
    op_code_t op_code;
    if (recv(process_context->socket_memoria, &op_code, sizeof(op_code_t), 0) <= 0)
    {
        log_error(process_context->logger, "Error al recibir opcode de memoria");
        return EXIT_FAILURE;
    }
    if (op_code != PAGE_CONTENT)
    {
        log_error(process_context->logger, "Error: el op_code recibido no es PAGE_CONTENT (%d)", op_code);
        return EXIT_FAILURE;
    }
    // Recibir el contenido de la página
    *page_content = malloc(page_size);
    if (!*page_content)
    {
        log_error(process_context->logger, "Error al reservar memoria para el contenido de la página");
        return EXIT_FAILURE;
    }

    ssize_t bytes = recv(process_context->socket_memoria, *page_content, page_size, 0);
    if (bytes <= 0)
    {
        log_error(process_context->logger, "Error al recibir el contenido de la página o conexión cerrada");
        free(*page_content);
        return EXIT_FAILURE;
    }

    log_debug(process_context->logger, "Contenido de la página recibido: tamaño=%d", page_size);
    return EXIT_SUCCESS;
}