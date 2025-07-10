#include "Include/Instrucitions_process/cycle_process.h"
#include "Include/Communication/CpuMessageSerialization.h"
#include "Include/cpu_main.h"



void * wait_interrupt(void* args)
{
    // Recibe el contexto del proceso
    t_cycle_process* process_context = (t_cycle_process*) args;
    int PID_received;
    log_debug(process_context->logger, "Iniciando hilo de interrupciones...");
    // Esperar interrupciones en el socket
    while (process_context->socket_interrupt)
    {
        
        // Esperar interrupción
        log_debug(process_context->logger, "Esperando interrupción...");
        
        // Recibir el PID de la interrupción
        recv(process_context->socket_interrupt, &PID_received, sizeof(int), 0);
        //-------------- Codigo de prueba para simular la recepción de un PID --------------
        //sleep(10);
        // Simular la recepción de un PID
        //PID_received = process_context->PID;
        //-------------------------------------------------------------------------------
        sem_wait(&sem_process_pid);
        if (PID_received == process_context->PID)
        {
            sem_post(&sem_process_pid);
            // Si el PID recibido es el mismo que el del proceso en ejecución
            log_debug(process_context->logger, "Interrupción recibida para el PID: %d", PID_received);

            sem_wait(&sem_process_interrupt_received);
            process_context->interrupt_received = true;
            sem_post(&sem_process_interrupt_received);
            // Esperar a que la interrupción sea atendida
            sem_wait(&sem_interrupt_attended);
        }
        else
        {
            sem_post(&sem_process_pid);
            // Si el PID recibido no es el mismo que el del proceso en ejecución
            log_debug(process_context->logger, "Interrupción descartada. PID: %d", PID_received);
            // Esto puede ser un error o una interrupción para otro proceso
        }
        // Aquí se puede agregar la lógica para manejar la interrupción
        // Por ejemplo, guardar el estado del proceso o realizar alguna acción específica
        
        
        
    }
    sem_post(&sem_process_pid);
    log_debug(process_context->logger, "Conexion perdida con el socket de interrupciones");
    // Cerrar el socket de interrupciones
    close(process_context->socket_interrupt);
    process_context->socket_interrupt = -1;
    return NULL;
}

void * wait_process(void* args)
{
    // Recibe el contexto del proceso
    t_cycle_process* process_context = (t_cycle_process*) args;
    log_debug(process_context->logger, "Iniciando hilo de recepción de procesos...");
    
    // Esperar procesos en el socket
    while (process_context->socket_dispatch)
    {
        
        // Esperar a recibir un proceso del kernel
        log_debug(process_context->logger, "Esperando proceso...");
        
        // Esperar a recibir un proceso del kernel

        if(deserialize_process(process_context))
        {
            log_error(process_context->logger, "Error al recibir el proceso desde el kernel");
            break;
        }
        sem_post(&sem_process_recieved);
        
    }
    
    log_debug(process_context->logger, "Conexion perdida con el socket de dispatch");
    // Cerrar el socket de dispatch
    close(process_context->socket_dispatch);
    process_context->socket_dispatch = -1;
    return NULL;
}




void * inst_noop(t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: NOOP", process_context->PID);
    return NULL;
}

void * inst_write(int direccion,char* datos, t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: WRITE - %d %s", process_context->PID, direccion, datos);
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

void * inst_io(char * dipositivo,int tiempo, t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: IO - %s %d", process_context->PID, dipositivo, tiempo);
    serialize_io_instruction(process_context, dipositivo, tiempo);
    return NULL;
}

void * inst_init_proc(char* path, int tamaño, t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: INIT_PROC - %s %d", process_context->PID, path, tamaño);
    serialize_init_proc(process_context->socket_memoria, path, tamaño, process_context->logger); 
    return NULL;
}

void * inst_dump_memory(t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: DUMP_MEMORY", process_context->PID);
    if (send_dump_memory(process_context) != EXIT_SUCCESS) {
        log_error(process_context->logger, "Error al enviar el dump de memoria");
        return NULL;
    }
    log_debug(process_context->logger, "Dump de memoria enviado correctamente");
    return NULL;
}

void * inst_exit(t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: EXIT", process_context->PID);
    if(send_exit(process_context) != EXIT_SUCCESS) {
        log_error(process_context->logger, "Error al enviar la instrucción de salida");
        return NULL;
    }
    log_debug(process_context->logger, "Instrucción de salida enviada correctamente");
    process_context->exit = true; // Marcar el proceso como terminado
    return NULL;
}

