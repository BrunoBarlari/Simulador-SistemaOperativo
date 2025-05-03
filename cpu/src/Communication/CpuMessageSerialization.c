#include "Include/Communication/CpuMessageSerialization.h"

t_proceso_cpu* deserialize_process(int socket_conection, t_log *logger)
{
    // paquete
    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer_V2));

    recv(socket_conection, &(paquete->op_code), sizeof(op_code_t), 0);

    if(paquete->op_code != KERNEL) {
        log_error(logger, "Error: el op_code recibido no es CPU_PROCESO");
        free(paquete->buffer);
        free(paquete);
        return -1;
    }

    recv(socket_conection, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);

    // stream
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    recv(socket_conection, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    // mostrar el mensaje 
    t_proceso_cpu proceso_recibido = malloc(paquete->buffer->stream_size + 1);
    memcpy(proceso_recibido->PID, paquete->buffer->stream, sizeof(uint32_t));
    memcpy(proceso_recibido->PC, paquete->buffer->stream + sizeof(uint32_t), sizeof(uint32_t));

    log_info(logger, "PID recibido: %d - PC recibido: %d", proceso_recibido->PID, proceso_recibido->PC);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return proceso_recibido;
}


void* deserialize_instruction()
{   
    recv();
    switch (instruccion)
    {
    case NOOP:

        break;

    case WRITE:
        deserialize_write();  
        ///
        write();
   
        break;
    
    case READ:
        deserialize_read();
        break;

    case GOTO: 
        deserialize_goto();
        break;

    case IO:
        deserialize_io();
        break;

    case INIT_PROC:
        break; 
        
    case DUMP_MEMORY:
        break;

    case EXIT:                    
        break;

    default:

        log_error(logger, "Error: instruccion no reconocida");
        break;
    }


}