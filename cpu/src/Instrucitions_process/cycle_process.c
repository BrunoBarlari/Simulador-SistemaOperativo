#include "Include/Instrucitions_process/cycle_process.h"




void * inst_noop(t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: NOOP", process_context->PID);
    return NULL;
}

void * inst_write(int direccion,char* datos, t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: WRITE - %d %s", process_context->PID, direccion, datos);
    // Hago la traduccion de la direccion 
    uint32_t address = address_traductor(direccion, process_context);
    log_debug(process_context->logger, "## PID: %d - Dirección traducida: %d", process_context->PID, address);
    // Envio write a memoria
    if(serialize_write_to_mem(process_context, address, strlen(datos), datos) == EXIT_FAILURE) {
        log_error(process_context->logger, "Error al enviar WRITE a memoria");
        return NULL;
    }
    //Esperar señal de ok
    char * respuesta = malloc(2);
    if (recv(process_context->socket_memoria, respuesta, 2, 0) == -1) {
        log_error(process_context->logger, "Error al recibir respuesta de memoria");
        free(respuesta);
        return NULL;
    }
    if(strncmp(respuesta, "OK", 2) != 0) {
        log_error(process_context->logger, "Respuesta de memoria no es OK: %s", respuesta);
        free(respuesta);
        return NULL;
    }
    log_debug(process_context->logger, "Respuesta de memoria OK");
    log_debug(process_context->logger, "## PID: %d - WRITE ejecutado correctamente", process_context->PID);
    free(respuesta);
    return NULL;
}

void * inst_read(int direccion,int tamaño ,t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: READ - %d %d", process_context->PID, direccion, tamaño);
    return NULL;
}

void * inst_goto(int jump, t_cycle_process* process_context)
{
    process_context->PC = jump;
    
    log_info(process_context->logger, "## PID: %d - Ejecutando: GOTO - %d", process_context->PID, jump);

    return NULL;
}

void * inst_io(char * dipositivo,int tiempo, t_cycle_process *process_context) //Bloquea
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: IO - %s %d", process_context->PID, dipositivo, tiempo);
    serialize_io_instruction(process_context, dipositivo, tiempo);
    return NULL;
}

void * inst_init_proc(char* path, int tamaño, t_cycle_process *process_context) //No bloquea
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: INIT_PROC - %s %d", process_context->PID, path, tamaño);
    serialize_init_proc(process_context->socket_dispatch, path, tamaño, process_context->logger); 
    return NULL;
}

void * inst_dump_memory(t_cycle_process *process_context) //Bloquea
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: DUMP_MEMORY", process_context->PID);
    if (send_dump_memory(process_context) != EXIT_SUCCESS) {
        log_error(process_context->logger, "Error al enviar el dump de memoria");
        return NULL;
    }
    log_debug(process_context->logger, "Dump de memoria enviado correctamente");
    return NULL;
}

void * inst_exit(t_cycle_process *process_context) //Bloquea
{   
    log_info(process_context->logger, "## PID: %d - Ejecutando: EXIT", process_context->PID);
    if(send_exit(process_context) != EXIT_SUCCESS) {
        log_error(process_context->logger, "Error al enviar la instrucción de salida");
        return NULL;
    }
    log_debug(process_context->logger, "Instrucción de salida enviada correctamente");
    process_context->process_returned = true; // Marcar el proceso como terminado
    return NULL;
}

