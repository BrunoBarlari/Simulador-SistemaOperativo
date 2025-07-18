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
#include "Include/cpu_main.h"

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
    int cpu_id = 1; // ID de la CPU, se puede modificar según sea necesario

    // Creo el nombre del Log segun ID
    char *log_name = malloc(20 * sizeof(char));
    sprintf(log_name, "Cpu_%d.log", cpu_id);
    // Crear el logger

    t_log *logger = log_create(log_name, "CPU", 1, LOG_LEVEL_INFO);

    int test_mode_kernel = 0; // Modo de prueba para el kernel, 1 para activar, 0 para desactivar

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
    logger = log_create("Cpu.log", "CPU", 1, log_level_from_string(config->LOG_LEVEL));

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

    op_code_t hand_shake_dispatch = HANDSHAKEDISPATCH;
    op_code_t hand_shake_interrupt = HANDSHAKEINTERRUPT;
    op_code_t hand_shake_memoria = HANDSHAKEMEMORIA;

    // Creo la variable para el proceso
    t_cycle_process *process_context;

    process_context = malloc(sizeof(t_cycle_process));

    // Inicializo la estructura del proceso
    process_context->socket_memoria = socket_memoria;
    process_context->socket_dispatch = socket_dispatch;
    process_context->socket_interrupt = socket_interrupt;
    process_context->PID = -1;
    process_context->PC = 0;
    process_context->logger = logger;
    process_context->interrupt_received = false;
    process_context->exit = false; // Inicializo la variable de salida

    send(socket_dispatch, &hand_shake_dispatch, sizeof(op_code_t), 0);
    send(socket_dispatch, &cpu_id, sizeof(uint32_t), 0);
    log_debug(logger, "HandShake de dispatch e ID enviados");

    // Handshake para interrupt
    send(socket_interrupt, &hand_shake_interrupt, sizeof(op_code_t), 0);
    send(socket_interrupt, &cpu_id, sizeof(uint32_t), 0);
    log_debug(logger, "HandShake de interrupt e ID enviados");

    // Handshake para memoria
    mem_params = malloc(sizeof(t_mem_params));
    send(socket_memoria, &hand_shake_memoria, sizeof(op_code_t), 0);
    // if(deserialize_mem_params(process_context, mem_params) != EXIT_SUCCESS)
    // {
    //     log_error(logger, "Error al deserializar los parámetros de memoria");
    //     free(mem_params);
    //     destruir_configuracion_cpu(config);
    //     log_destroy(logger);
    //     return EXIT_FAILURE;
    // }
    log_debug(logger, "HandShake a memoria enviado");

    // Inicializo los semáforos
    sem_init(&sem_interrupt_attended, 0, 0);
    sem_init(&sem_process_pid, 0, 1);
    sem_init(&sem_process_interrupt_received, 0, 1);
    sem_init(&sem_execute_process, 0, 1);
    sem_init(&sem_process_recieved, 0, 0);

    // Creo hilo para recibir procesos
    pthread_t process_thread;
    // Lanzo el hilo de recepción de procesos
    if (pthread_create(&process_thread, NULL, wait_process, (void *)process_context) != 0)
    {
        log_error(logger, "Error al crear el hilo de recepción de procesos.");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Creo hilo para esperar interrupciones
    pthread_t interrupt_thread;

    // Lanzo el hilo de interrupciones
    if (pthread_create(&interrupt_thread, NULL, wait_interrupt, (void *)process_context) != 0)
    {
        log_error(logger, "Error al crear el hilo de interrupciones.");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    //

    while (true)
    {

        sem_wait(&sem_process_recieved);
        while (process_context->exit == false)
        {

            // sleep(5); // El sleep no se tiene en cuenta en las metricas de tiempo de ejecución de cpu
            time_t start = time(NULL);
            while (time(NULL) - start < 10)
            {
                // bucle activo, sin hacer nada
            }

            log_debug(logger, "Corriendo el ciclo de ejecución...");
            // Inicio Fetch
            log_debug(logger, "Iniciando fetch...");
            // Enviar PID y PC a la memoria
            
            if (test_mode_kernel != 1)
            {
                if (serialize_send_inst_request(process_context))
                {
                    log_error(logger, "Error al serializar el proceso para la memoria");
                    break;
                }
                log_debug(logger, "Iniciando Decode");
                process_context->PC++;
                if (deserialize_mem_instruction(process_context))
                {
                    log_error(logger, "Error al deserializar el proceso desde la memoria");
                    break;
                }
            }
            else
            {
                log_debug(logger, "Iniciando Decode");
                process_context->PC++;
                log_debug(process_context->logger, "Modo de prueba simular intrucciones");
                log_debug(logger, "Iniciando Execute...");
                inst_io("TECLADO", 2300, process_context);
            }

            // Checkear si hay interrupción
            log_debug(logger, "Iniciando CheckInterrupt...");
            if (process_context->interrupt_received)
            {
                log_debug(logger, "Interrupción recibida. PID: %d", process_context->PID);

                // Enviar op_code DESALOJO y luego PID y PC al kernel
                op_code_t desalojo_op = DESALOJO;
                send(socket_dispatch, &desalojo_op, sizeof(op_code_t), 0);
                send(socket_dispatch, &process_context->PID, sizeof(uint32_t), 0);
                send(socket_dispatch, &process_context->PC, sizeof(uint32_t), 0);
                log_debug(logger, "Enviando DESALOJO con PID: %d y PC: %d al kernel", process_context->PID, process_context->PC);

                sem_wait(&sem_process_interrupt_received);
                process_context->interrupt_received = false;
                sem_post(&sem_process_interrupt_received);

                // Aviso al hilo de interrupciones que la interrupción ha sido atendida
                sem_post(&sem_interrupt_attended);
            }
            else
            {
                log_debug(logger, "No hay interrupción");
            }

            if (process_context->exit != false)
            {
                log_debug(logger, "El proceso ha terminado. PID: %d, PC: %d", process_context->PID, process_context->PC);
                sem_post(&sem_execute_process);
                break;
            }
        }
    }

    // Liberar recursos
    destruir_configuracion_cpu(config);
    log_destroy(logger);
    free(process_context);

    return EXIT_SUCCESS;
}