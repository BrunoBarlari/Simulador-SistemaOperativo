#include "Include/Communication/CpuMessageSerialization.h"
#include "Include/Instrucitions_process/cycle_process.h"


int deserialize_process(struct t_cycle_process *process_context)
{
    // Paquete
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer_V2));

    recv(process_context->socket_dispatch, &(paquete->op_code), sizeof(op_code_t), 0);

    if(paquete->op_code != HANDSHAKEDISPATCH) {
        log_error(process_context->logger, "Error: el op_code recibido no es KERNEL");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    recv(process_context->socket_dispatch, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);

    // Stream
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    recv(process_context->socket_dispatch, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    // Mostrar el mensaje 
    sem_wait(&sem_process_pid);
    memcpy(&(process_context->PID), paquete->buffer->stream, sizeof(uint32_t));
    sem_post(&sem_process_pid);
    memcpy(&(process_context->PC), paquete->buffer->stream + sizeof(uint32_t), sizeof(uint32_t));

    log_debug(process_context->logger, "PID recibido: %d - PC recibido: %d", process_context->PID, process_context->PC);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int serialize_mem_process(struct t_cycle_process *process_context)
{
    // Paquete
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer_V2));

    // Serializar el proceso
    paquete->buffer->stream_size = sizeof(uint32_t) * 2;
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    memcpy(paquete->buffer->stream, &(process_context->PID), sizeof(uint32_t));
    memcpy(paquete->buffer->stream + sizeof(uint32_t), &(process_context->PC), sizeof(uint32_t));

    // Enviar el proceso a memoria
    send(process_context->socket_memoria, &(paquete->op_code), sizeof(op_code_t), 0);
    send(process_context->socket_memoria, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    send(process_context->socket_memoria, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int deserialize_mem_process(struct t_cycle_process *process_context) {
    // Paquete
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer_V2));

    // Recibir el op_code
    recv(process_context->socket_memoria, &(paquete->op_code), sizeof(op_code_t), 0);
    
    // Validar que el op_code sea válido
    if (paquete->op_code == HANDSHAKEMEMORIA) {
        log_error(process_context->logger, "Error: el op_code recibido no es válido");
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Recibir el tamaño del stream
    recv(process_context->socket_dispatch, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    // Recibir el stream       
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    recv(process_context->socket_dispatch, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    uint8_t instruction; 

    memcpy(&instruction, paquete->buffer->stream, sizeof(uint8_t)); // Instrucción

    // Deserializar según la instrucción
    switch (instruction) {
        case NOOP:
            inst_noop(process_context->logger);
            break;

        case WRITE: // numero tamano y string
            uint32_t write_adress, write_data_size;
            char *write_data;

            // Asignar parametros
            memcpy(&(write_adress), paquete->buffer->stream + sizeof(uint8_t), sizeof(uint32_t));
            memcpy(&(write_data_size), paquete->buffer->stream + sizeof(uint8_t) + sizeof(uint32_t), sizeof(uint32_t));
            write_data = malloc(write_data_size);
            memcpy(write_data, paquete->buffer->stream + sizeof(uint8_t) + sizeof(uint32_t) * 2, write_data_size);
            // Ejecutar la instrucción
            inst_write(write_adress, write_data, process_context->logger);

            free(write_data);

            break;

        case READ: // direccion y tamano
            uint32_t read_adress, read_size;
            memcpy(&read_adress, paquete->buffer->stream + sizeof(uint8_t), sizeof(uint32_t)); // Dirección
            memcpy(&read_size, paquete->buffer->stream + sizeof(uint8_t) + sizeof(uint32_t), sizeof(uint32_t)); // Tamaño

            // Ejecutar la instrucción
            inst_read(read_adress, read_size, process_context->logger);
            
            break;

        case GOTO: // int (PC)
            uint32_t goto_PC;
            memcpy(&goto_PC, paquete->buffer->stream + sizeof(uint8_t), sizeof(uint32_t)); // Valor
            
            // Ejecutar la instrucción
            inst_goto(goto_PC, process_context->logger);

            break;

        case IO_INSTRUCTION: // tamano dispositivo (string) y tiempo
            uint32_t time, device_size;
            char* device_name;
            
            memcpy(&device_size, paquete->buffer->stream + sizeof(uint8_t), sizeof(uint32_t)); // Tamaño string
            device_name = malloc(device_size);
            memcpy(&device_name, paquete->buffer->stream + sizeof(uint8_t) + sizeof(uint32_t), device_size); // Dispositivo
            memcpy(&time, paquete->buffer->stream + sizeof(uint8_t) + sizeof(uint32_t) + device_size, sizeof(uint32_t)); // Tiempo

            // Ejecutar la instrucción 
            inst_io(device_name, time, process_context->logger);
            free(device_name);
            break;

        case INIT_PROC: //tamano(del string) archivo (string) y tamano(del archivo)
            uint32_t path_size, file_size;
            char* file_path;

            memcpy(&file_size, paquete->buffer->stream + sizeof(uint8_t), sizeof(uint32_t)); // Tamaño
            file_path = malloc(path_size); // Archivo de instrucciones
            memcpy(file_path, paquete->buffer->stream + sizeof(uint8_t) + sizeof(uint32_t), path_size); // Archivo de instrucciones
            memcpy(&path_size, paquete->buffer->stream + sizeof(uint8_t) + sizeof(uint32_t) + path_size, sizeof(uint32_t)); // Tamaño

            // Ejecutar la instrucción 
            inst_init_proc(file_path, file_size, process_context->logger);
            
            free(file_path);
            break;

        case DUMP_MEMORY:
            // Ejecutar la instrucción
            inst_dump_memory(process_context->logger);        
            break;

        case EXIT_INSTRUCTION:
            // Ejecutar la instrucción
            inst_exit(process_context->logger);
            break;
    }

    // Liberar memoria
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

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

//     log_info(logger, "PID recibido: %d - PC recibido: %d", proceso_recibido->PID, proceso_recibido->PC);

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