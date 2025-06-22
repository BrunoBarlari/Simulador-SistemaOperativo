#include "Include/Instrucitions_process/cycle_process.h"

sem_t sem_process_pid;
sem_t sem_process_interrupt_received;
sem_t sem_interrupt_attended;


void * wait_interrupt(void* args)
{
    // Recibe el contexto del proceso
    struct t_cycle_process* process_context = (struct t_cycle_process*) args;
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

void * inst_noop(t_log* logger)
{
    log_debug(logger, "Instrucción NOOP recibida.");
    return NULL;
}

void * inst_write(int direccion,char* datos, t_log* logger)
{
    log_debug(logger, "Instrucción WRITE recibida.");
    return NULL;
}

void * inst_read(int direccion,int tamaño ,t_log* logger)
{
    log_debug(logger, "Instrucción READ recibida.");
    return NULL;
}

void * inst_goto(int jump, t_log* logger)
{
    log_debug(logger, "Instrucción GOTO recibida.");
    return NULL;
}

void * inst_io(char * dipositivo,int tiempo, t_log* logger)
{
    log_debug(logger, "Instrucción IO recibida.");
    return NULL;
}

void * inst_init_proc(char* path, int tamaño, t_log* logger)
{
    log_debug(logger, "Instrucción INIT_PROC recibida.");
    
    return NULL;
}

void * inst_dump_memory(t_log* logger)
{
    log_debug(logger, "Instrucción DUMP_MEMORY recibida.");
    return NULL;
}

void * inst_exit(t_log* logger)
{
    log_debug(logger, "Instrucción EXIT recibida.");
    return NULL;
}


// void* execute(instruccion, t_log* logger){
    
//     switch (instruccion)
//     {
//     case NOOP:
//         break;

//     case WRITE:    
//         break;
    
//     case READ:
//         break;

//     case GOTO:    
//         break;

//     case IO:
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