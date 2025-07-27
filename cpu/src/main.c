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
#include "Include/Instrucitions_process/tlb_module.h"


sem_t sem_process_pid;
sem_t sem_process_interrupt_received;
sem_t sem_interrupt_attended;

t_mem_params *mem_params;

// tlb_algoritmo_t tlb_algorithm;
int tlb_max_entries;

int main(int argc, char *argv[])
{
    // Validar argumentos
    if (validate_arguments(argc, argv) == EXIT_FAILURE)
    {
        return EXIT_FAILURE;
    }

    int socket_dispatch;
    int socket_interrupt;
    int socket_memoria;
    int cpu_id = atoi(argv[1]); // ID de la CPU, se puede modificar según sea necesario
    op_code_t op_code_desalojo = DESALOJO;


    pthread_t interrupt_thread;

    t_log *logger = log_cpu_create(cpu_id, LOG_LEVEL_INFO);
    // Cargar configuración desde archivo
    t_cpu_config *config = cargar_configuracion_cpu("../src/configs.config", logger);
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

    //Inicializo TLB
    if(config->ENTRADAS_TLB != NULL && atoi(config->ENTRADAS_TLB) > 0) {
        tlb_max_entries = atoi(config->ENTRADAS_TLB);
        if (strcmp(config->REEMPLAZO_TLB, "FIFO") == 0) {
            tlb_init(tlb_max_entries, FIFO);
        } else if (strcmp(config->REEMPLAZO_TLB, "LRU") == 0) {
            tlb_init(tlb_max_entries, LRU);
        } else {
            log_error(logger, "Algoritmo de reemplazo de TLB no válido: %s", config->REEMPLAZO_TLB);
            destruir_configuracion_cpu(config);
            log_destroy(logger);
            return EXIT_FAILURE;
        }
    } else {
        log_debug(logger, "TLB deshabilitada");
    }

    //Inicializo los parámetros de la caché
    initialize_cache_params(atoi(config->ENTRADAS_CACHE), mem_params->page_size, config->REEMPLAZO_CACHE,process_context->logger);

    // Inicializo los semáforos
    initialize_semaphores();

    // Lanzo el hilo de interrupciones
    
    if (pthread_create(&interrupt_thread, NULL, wait_interrupt, (void *)process_context) != 0) {
        log_error(process_context->logger, "Error al crear el hilo de interrupciones.");
        return EXIT_FAILURE;
    }

    log_debug(process_context->logger, "Iniciando modulo ciclo Instruccion...");
    while (!process_context->conection_failed)
    {
        // Esperar a recibir un proceso del dispatch
        log_debug(process_context->logger, "Esperando recibir un proceso del dispatch...");
        if(deserialize_process(process_context) == EXIT_FAILURE)
        {
            log_error(process_context->logger, "Error al deserializar el proceso desde el dispatch");
            process_context->conection_failed = true;
            break;
        }
        while (!process_context->process_returned && !process_context->conection_failed)
        {
            log_debug(process_context->logger, "Corriendo el ciclo de ejecución...");
            // Inicio Fetch
            log_debug(process_context->logger, "Iniciando fetch...");
            // Enviar PID y PC a la memoria
            log_debug(process_context->logger, "Iniciando Decode");
            if (serialize_send_inst_request(process_context))
            {
                log_error(process_context->logger, "Error al serializar el proceso para la memoria");
                break;
            }
            // Log obligatorio
            log_info(process_context->logger, "## PID: %d - FETCH - Program Counter: %d", process_context->PID, process_context->PC);
            process_context->PC++;
            if (deserialize_mem_instruction(process_context) != EXIT_SUCCESS)
            {
                log_error(process_context->logger, "Error al deserializar el proceso desde la memoria");
                process_context->conection_failed = true;
                break;
            }
       
            // Checkear si hay interrupción
            log_debug(process_context->logger, "Iniciando CheckInterrupt...");
            sem_wait(&sem_process_interrupt_received);
            if (process_context->interrupt_received)
            {
                log_debug(process_context->logger, "Interrupción recibida. PID: %d", process_context->PID);
                //Envio opcode DESALOJO
                if(send(process_context->socket_dispatch, &op_code_desalojo, sizeof(op_code_t), 0) == -1) {
                    log_error(process_context->logger, "Error al enviar DESALOJO a Kernel");
                    return EXIT_FAILURE;
                }
                // Enviar PID y PC al kernel
                send_process_to_kernel(process_context);
                log_debug(process_context->logger, "Enviando PID y PC al kernel: PID=%d, PC=%d", process_context->PID, process_context->PC);
                process_context->interrupt_received = false;
                process_context->process_returned = true; // Marcar el proceso como terminado
                // Aviso al hilo de interrupciones que la interrupción ha sido atendida
                sem_post(&sem_interrupt_attended);
            }
            else
            {
                log_debug(process_context->logger, "No hay interrupción");
            }
            sem_post(&sem_process_interrupt_received);
            // Checkear si el proceso se desalojó
            if (process_context->process_returned)
            {
                if (clear_process_entries(process_context) == EXIT_FAILURE)
                {
                    log_error(process_context->logger, "Error al limpiar entradas de caché y TLB para el PID %d", process_context->PID);
                    process_context->conection_failed = true;
                    break;
                }
                log_debug(process_context->logger, "Entradas de caché y TLB limpiadas correctamente para el PID %d", process_context->PID);
            }
        }
    }
    // Liberar recursos
    log_debug(process_context->logger, "Cerrando CPU y liberando recursos");
    destruir_configuracion_cpu(config);
    log_destroy(process_context->logger);
    free(process_context);
    pthread_detach(interrupt_thread);
    sem_destroy(&sem_interrupt_attended);
    sem_destroy(&sem_process_pid);
    sem_destroy(&sem_process_interrupt_received);

    return EXIT_SUCCESS;
}