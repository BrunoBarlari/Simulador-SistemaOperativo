#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>

#include "utils/Client/include/client_connection.h"
#include "Include/cpu_config.h"
#include "Include/Communication/CpuCommunicationProtocol.h"
#include "Include/Communication/CpuConnections.h"
#include "Include/Communication/CpuMessageSerialization.h"
#include "Include/Instrucitions_process/cycle_process.h"
#include "Include/cpu_init.h"


sem_t sem_process_pid;
sem_t sem_process_interrupt_received;
sem_t sem_interrupt_attended;
sem_t sem_execute_process;
sem_t sem_process_recieved;

t_mem_params *mem_params;

// tlb_algoritmo_t tlb_algorithm;
int tlb_max_entries;

int main(int argc, char *argv[])
{
    int socket_dispatch;
    int socket_interrupt;
    int socket_memoria;
    int cpu_id = 2; // ID de la CPU, se puede modificar según sea necesario
    int test_mode_kernel = 0; // Modo de prueba para el kernel, 1 para activar, 0 para desactivar

    t_log *logger = log_cpu_create(cpu_id, LOG_LEVEL_INFO);
    // Cargar configuración desde archivo
    t_cpu_config *config = cargar_configuracion_cpu("src/configs.config", logger);
    if (config == NULL)
    {
        log_error(logger, "Error al cargar la configuración. Finalizando CPU.");
        log_destroy(logger);
        return EXIT_FAILURE;
    }
    // Establecer nivel de log según configuración
    log_destroy(logger);
    logger = log_cpu_create(cpu_id, log_level_from_string(config->LOG_LEVEL));

    // Conexión con el Kernel - puerto dispatch
    if (create_socket_client(logger, config->IP_KERNEL, config->PUERTO_KERNEL_DISPATCH, &socket_dispatch) == -1)
    {
        log_info(logger, "IP: %s", config->IP_KERNEL);
        log_info(logger, "Puerto: %s", config->PUERTO_KERNEL_DISPATCH);
        log_error(logger, "No se pudo establecer conexión con el Kernel (dispatch)");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Conexión con el Kernel - puerto interrupt
    if (create_socket_client(logger, config->IP_KERNEL, config->PUERTO_KERNEL_INTERRUPT, &socket_interrupt) == -1)
    {
        log_error(logger, "No se pudo establecer conexión con el Kernel (interrupt)");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    if (create_socket_client(logger, config->IP_MEMORIA, config->PUERTO_MEMORIA, &socket_memoria) == -1)
    {
        log_error(logger, "No se pudo establecer conexión con la memoria");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Conexiones establecidas con el Kernel");
    log_info(logger, "Conexiones establecidas con el Kernel");
    log_info(logger, "Conexiones establecidas con Memoria");
    log_info(logger, "Configuración cargada exitosamente");

    // Creo la variable para el proceso
    t_cycle_process *process_context;
    process_context = malloc(sizeof(t_cycle_process));
    initialize_process_context(process_context, socket_dispatch, socket_interrupt, socket_memoria, logger);

    // Handshake con el Dispatch
    if (handshake_with_dispatch(cpu_id, process_context) == EXIT_FAILURE)
    {
        log_error(logger, "Error al realizar el handshake con el dispatch");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Handshake con el Interrupt
    if (handshake_with_interrupt(cpu_id, process_context) == EXIT_FAILURE)
    {
        log_error(logger, "Error al realizar el handshake con el interrupt");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Handshake con la memoria
    if(handshake_with_memory(process_context) == EXIT_FAILURE)
    {
        log_error(logger, "Error al deserializar los parámetros de memoria");
        free(mem_params);
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    //Inicializo los parámetros de la caché
    iniatilize_cache_params(atoi(config->ENTRADAS_CACHE), mem_params->page_size, config->REEMPLAZO_CACHE,process_context->logger);

    // Inicializo los semáforos
    initialize_semaphores();

    // Creo hilos de interrupción y de ejecución
    if(throw_threads(process_context) == EXIT_FAILURE)
    {
        log_error(logger, "Error al crear los hilos de interrupción y ejecución");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }
    // Ciclo de ejecución del CPU
    while (!process_context->conection_failed)
    {
        log_debug(process_context->logger, "Iniciando modulo ciclo Instruccion...");
        sem_wait(&sem_process_recieved);
        while (!process_context->exit && !process_context->conection_failed)
        {
            sleep(10);
            log_debug(process_context->logger, "Corriendo el ciclo de ejecución...");
            // Inicio Fetch
            log_debug(process_context->logger, "Iniciando fetch...");
            // Enviar PID y PC a la memoria
            log_debug(process_context->logger, "Iniciando Decode");
            if (test_mode_kernel != 1)
            {
                if (serialize_send_inst_request(process_context))
                {
                    log_error(process_context->logger, "Error al serializar el proceso para la memoria");
                    break;
                }
                process_context->PC++;
                if (deserialize_mem_instruction(process_context) != EXIT_SUCCESS)
                {
                    log_error(process_context->logger, "Error al deserializar el proceso desde la memoria");
                    process_context->conection_failed = true;
                    break;
                }
            }
            else
            {
                process_context->PC++;
                log_debug(process_context->logger, "Modo de prueba simular intrucciones");
                log_debug(process_context->logger, "Iniciando Execute...");
                inst_io("TECLADO", 5000, process_context);
            }
            // Checkear si hay interrupción
            log_debug(process_context->logger, "Iniciando CheckInterrupt...");
            if (process_context->interrupt_received)
            {
                log_debug(process_context->logger, "Interrupción recibida. PID: %d", process_context->PID);
                // Enviar PID y PC al kernel
                send(socket_dispatch, &process_context->PID, sizeof(int), 0);
                send(socket_dispatch, &process_context->PC, sizeof(int), 0);
                log_debug(process_context->logger, "Enviando PID y PC al kernel");

                sem_wait(&sem_process_interrupt_received);
                process_context->interrupt_received = false;
                sem_post(&sem_process_interrupt_received);

                // Aviso al hilo de interrupciones que la interrupción ha sido atendida
                sem_post(&sem_interrupt_attended);
            }
            else
            {
                log_debug(process_context->logger, "No hay interrupción");
            }
            

            if (process_context->exit != false)
            {
                log_debug(process_context->logger, "El proceso ha terminado. PID: %d, PC: %d", process_context->PID, process_context->PC);
                sem_post(&sem_execute_process);
                break;
            }
        }
    }
    // Liberar recursos
    log_debug(process_context->logger, "Cerrando CPU y liberando recursos");
    destruir_configuracion_cpu(config);
    log_destroy(process_context->logger);
    free(process_context);
    sem_destroy(&sem_interrupt_attended);
    sem_destroy(&sem_process_pid);
    sem_destroy(&sem_process_interrupt_received);
    sem_destroy(&sem_execute_process);
    sem_destroy(&sem_process_recieved);

    return EXIT_SUCCESS;
}
