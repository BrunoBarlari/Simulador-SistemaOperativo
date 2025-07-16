#include "Include/Communication/CpuCommunicationProtocol.h"

void * wait_interrupt(void* args)
{
    // Recibe el contexto del proceso
    t_cycle_process* process_context = (t_cycle_process*) args;
    int PID_received;
    log_debug(process_context->logger, "Iniciando hilo de interrupciones...");
    // Esperar interrupciones en el socket
    while (recv(process_context->socket_interrupt, &PID_received, sizeof(int), 0) > 0)
    {
        
        // Esperar interrupción
        log_debug(process_context->logger, "Esperando interrupción... ");
        
        // Recibir el PID de la interrupción
        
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
    process_context->conection_failed = true;
    return NULL;
}

void * wait_process(void* args)
{
    // Recibe el contexto del proceso
    t_cycle_process* process_context = (t_cycle_process*) args;
    log_debug(process_context->logger, "Iniciando hilo de recepción de procesos...");
    
    // Esperar procesos en el socket
    // Esperar a recibir un proceso del kernel
    log_debug(process_context->logger, "Esperando proceso...");

    while (deserialize_process(process_context) !=1)
    {
        // Esperar a recibir un proceso del kernel
        sem_post(&sem_process_recieved);
        
    }
    
    log_debug(process_context->logger, "Conexion perdida con el socket de dispatch");
    // Cerrar el socket de dispatch
    close(process_context->socket_dispatch);
    process_context->socket_dispatch = -1;
    process_context->conection_failed = true;
    sem_post(&sem_process_recieved);
    return NULL;
}

// void * wait_memory(void* args)
// {
//     // Recibe el contexto del proceso
//     t_cycle_process* process_context = (t_cycle_process*) args;
//     op_code_t op_code;
//     log_debug(process_context->logger, "Iniciando hilo de recepción de memoria...");
    
//     // Esperar procesos en el socket
//     // Esperar a recibir un proceso del kernel
//     log_debug(process_context->logger, "Esperando memoria...");
//     while (recv(process_context->socket_memoria, &op_code, sizeof(op_code), 0) > 0)
//     {
//         log_debug(process_context->logger, "HILO MEMORIA op_code recibido: %d", op_code);
//         switch (op_code)
//         {
//             case MEM_PARAMETERS
//                 if(deserialize_mem_params(process_context) != EXIT_SUCCESS)
//                 {
//                     log_error(process_context->logger, "Error al deserializar los parámetros de memoria");
//                     process_context->conection_failed = true;
//                     break;
//                 }
//                 log_debug(process_context->logger, "Parámetros de memoria deserializados correctamente");
//                 sem_post(&sem_mem_params);
//                 break;
//             default:
//                 log_error(process_context->logger, "Código de operación desconocido: %d", op_code);
//                 break;
//         }
//     }
       
//     log_debug(process_context->logger, "Conexion perdida con el socket de memoria");
//     // Cerrar el socket de memoria
//     close(process_context->socket_memoria);
//     process_context->socket_memoria = -1;
//     process_context->conection_failed = true;
//     sem_post(&sem_process_recieved);
//     return NULL;
// }