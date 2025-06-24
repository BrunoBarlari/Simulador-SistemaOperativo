#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdbool.h>
#include <pthread.h>
#include <semaphore.h>
#include <commons/log.h>

#include "utils/Client/include/client_connection.h"
#include "Include/cpu_config.h"
#include "Include/Communication/CpuCommunicationProtocol.h"
#include "Include/Communication/CpuConnections.h"
#include "Include/Communication/CpuMessageSerialization.h"
#include "Include/Instrucitions_process/cycle_process.h"

// =============================================================================
// VARIABLES GLOBALES
// =============================================================================

static sem_t sem_interrupt_attended;
static sem_t sem_process_pid;
static sem_t sem_process_interrupt_received;

// =============================================================================
// FUNCIÓN PRINCIPAL DE LA CPU
// =============================================================================

int main(int argc, char *argv[])
{
    int socket_dispatch;
    int socket_interrupt;
    int socket_memoria;
    int cpu_id = 1; // ID de la CPU, puede ser modificado según sea necesario

    // Creo el nombre del Log segun ID
    char *log_name = malloc(20 * sizeof(char));
    sprintf(log_name, "Cpu_%d.log", cpu_id);
    // Crear el logger

    t_log *logger = log_create(log_name, "CPU", 1, LOG_LEVEL_DEBUG);

    // Realizar handshakes con otros módulos
    if (!_perform_module_handshakes(&sockets, logger))
    {
        exit_code = EXIT_FAILURE;
        goto cleanup;
    }

    // Inicializar contexto de proceso y semáforos
    if (!_initialize_process_context(&process_context, &sockets, logger))
    {
        exit_code = EXIT_FAILURE;
        goto cleanup;
    }

    // Ejecutar ciclo principal de la CPU
    _execute_cpu_main_loop(process_context, logger);

cleanup:
    _cleanup_cpu_resources(process_context, config, &sockets, logger);
    return exit_code;
}

// =============================================================================
// FUNCIONES AUXILIARES PRIVADAS
// =============================================================================

static bool _initialize_basic_logger(t_log **logger)
{
    *logger = log_create("Cpu.log", "CPU", 1, LOG_LEVEL_DEBUG);
    if (!*logger)
    {
        perror("Error al crear el logger básico de la CPU");
        return false;
    }
    return true;
}

static bool _load_cpu_configuration(t_cpu_config **config, t_log *logger)
{
    *config = cargar_configuracion_cpu("src/configs.config", logger);
    if (!*config)
    {
        log_error(logger, "Error al cargar la configuración. Finalizando CPU.");
        return false;
    }

    log_debug(logger, "Configuración de la CPU cargada correctamente");
    return true;
}

static bool _reinitialize_logger_with_config(t_log **logger, t_cpu_config *config)
{
    log_destroy(*logger);
    *logger = log_create("Cpu.log", "CPU", 1, log_level_from_string(config->LOG_LEVEL));

    if (!*logger)
    {
        perror("Error al reinicializar el logger con configuración");
        return false;
    }
    return true;
}

static bool _establish_module_connections(t_cpu_sockets *sockets, t_cpu_config *config, t_log *logger)
{
    // Conexión con Kernel - puerto dispatch
    if (create_socket_client(logger, config->IP_KERNEL, config->PUERTO_KERNEL_DISPATCH,
                             &sockets->socket_dispatch) == -1)
    {
        log_error(logger, "No se pudo establecer conexión con el Kernel (dispatch)");
        log_debug(logger, "IP: %s, Puerto: %s", config->IP_KERNEL, config->PUERTO_KERNEL_DISPATCH);
        return false;
    }

    // Conexión con Kernel - puerto interrupt
    if (create_socket_client(logger, config->IP_KERNEL, config->PUERTO_KERNEL_INTERRUPT,
                             &sockets->socket_interrupt) == -1)
    {
        log_error(logger, "No se pudo establecer conexión con el Kernel (interrupt)");
        return false;
    }

    // Conexión con Memoria
    if (create_socket_client(logger, config->IP_MEMORIA, config->PUERTO_MEMORIA,
                             &sockets->socket_memoria) == -1)
    {
        log_error(logger, "No se pudo establecer conexión con la Memoria");
        return false;
    }

    log_debug(logger, "Conexiones establecidas con el Kernel");
    log_debug(logger, "Conexiones establecidas con el Kernel");
    log_debug(logger, "Conexiones establecidas con Memoria");
    log_debug(logger, "Configuración cargada exitosamente");

    op_code_t hand_shake_dispatch = HANDSHAKEDISPATCH;
    op_code_t hand_shake_interrupt = HANDSHAKEINTERRUPT;
    op_code_t hand_shake_memoria = HANDSHAKEMEMORIA;

    send(socket_dispatch, &hand_shake_dispatch, sizeof(op_code_t), 0);
    send(socket_dispatch, &cpu_id, sizeof(uint32_t), 0);
    log_debug(logger, "HandShake de dispatch e ID enviados");

    // Handshake para interrupt
    send(socket_interrupt, &hand_shake_interrupt, sizeof(op_code_t), 0);
    send(socket_interrupt, &cpu_id, sizeof(uint32_t), 0);
    log_debug(logger, "HandShake de interrupt e ID enviados");
    send(socket_memoria, &hand_shake_memoria, sizeof(op_code_t), 0);
    log_debug(logger, "HandShake a memoria enviado");

    // Aquí va el resto del código de ejecución de la CPU

    // Creo la variable para el proceso
    struct t_cycle_process *process_context;

    process_context = malloc(sizeof(struct t_cycle_process));

    // Inicializo la estructura del proceso
    process_context->socket_memoria = socket_memoria;
    process_context->socket_dispatch = socket_dispatch;
    process_context->socket_interrupt = socket_interrupt;
    process_context->PID = -1;
    process_context->PC = 0;
    process_context->logger = logger;
    process_context->interrupt_received = false;

    // Inicializo los semáforos
    sem_init(&sem_interrupt_attended, 0, 0);
    sem_init(&sem_process_pid, 0, 1);
    sem_init(&sem_process_interrupt_received, 0, 1);

    // Creo hilo para esperar interrupciones
    pthread_t interrupt_thread;

    static bool _perform_module_handshakes(t_cpu_sockets * sockets, t_log * logger)
    {
        uint32_t cpu_id = 1;

        // Handshake con dispatch
        op_code_t handshake_dispatch = HANDSHAKEDISPATCH;
        if (send(sockets->socket_dispatch, &handshake_dispatch, sizeof(op_code_t), 0) == -1 ||
            send(sockets->socket_dispatch, &cpu_id, sizeof(uint32_t), 0) == -1)
        {
            log_error(logger, "Error en handshake con dispatch");
            return false;
        }
        log_debug(logger, "HandShake de dispatch e ID enviados");

        // Handshake con interrupt
        op_code_t handshake_interrupt = HANDSHAKEINTERRUPT;
        if (send(sockets->socket_interrupt, &handshake_interrupt, sizeof(op_code_t), 0) == -1 ||
            send(sockets->socket_interrupt, &cpu_id, sizeof(uint32_t), 0) == -1)
        {
            log_error(logger, "Error en handshake con interrupt");
            return false;
        }
        log_debug(logger, "HandShake de interrupt e ID enviados");

        // Handshake con memoria
        op_code_t handshake_memoria = HANDSHAKEMEMORIA;
        if (send(sockets->socket_memoria, &handshake_memoria, sizeof(op_code_t), 0) == -1)
        {
            log_error(logger, "Error en handshake con memoria");
            return false;
        }
        log_debug(logger, "HandShake a memoria enviado");

        return true;
    }

    static bool _initialize_process_context(struct t_cycle_process * *process_context,
                                            t_cpu_sockets * sockets, t_log * logger)
    {
        *process_context = malloc(sizeof(struct t_cycle_process));
        if (!*process_context)
        {
            log_error(logger, "Error al alocar memoria para el contexto del proceso");
            return false;
        }

        // Inicializar estructura del proceso
        (*process_context)->socket_memoria = sockets->socket_memoria;
        (*process_context)->socket_dispatch = sockets->socket_dispatch;
        (*process_context)->socket_interrupt = sockets->socket_interrupt;
        (*process_context)->PID = -1;
        (*process_context)->PC = 0;
        (*process_context)->logger = logger;
        (*process_context)->interrupt_received = false;

        // Inicializar semáforos
        if (sem_init(&sem_interrupt_attended, 0, 0) == -1 ||
            sem_init(&sem_process_pid, 0, 1) == -1 ||
            sem_init(&sem_process_interrupt_received, 0, 1) == -1)
        {
            log_error(logger, "Error al inicializar semáforos");
            free(*process_context);
            *process_context = NULL;
            return false;
        }

        // Crear hilo de interrupciones
        pthread_t interrupt_thread;
        if (pthread_create(&interrupt_thread, NULL, wait_interrupt, (void *)*process_context) != 0)
        {
            log_error(logger, "Error al crear el hilo de interrupciones");
            free(*process_context);
            *process_context = NULL;
            return false;
        }

        log_debug(logger, "Contexto de proceso y semáforos inicializados correctamente");
        return true;
    }

    static void _execute_cpu_main_loop(struct t_cycle_process * process_context, t_log * logger)
    {
        while (true)
        {
            log_debug(logger, "Esperando proceso...");

            // Recibir proceso desde el kernel
            if (deserialize_process(process_context))
            {
                log_error(logger, "Error al recibir el proceso desde el kernel");
                break;
            }

            log_debug(logger, "RECIBO EL PID: %d", process_context->PID);

            // Ejecutar proceso mientras esté activo
            while (process_context->PID != -1)
            {
                sleep(20);
                log_debug(logger, "Corriendo el ciclo de ejecución...");
                // Inicio Fetch
                log_debug(logger, "Iniciando fetch...");
                // Enviar PID y PC a la memoria
                if (serialize_send_inst_request(process_context))
                {
                    log_error(logger, "Error al serializar el proceso para la memoria");
                    break;
                }
                if (deserialize_mem_instruction(process_context))
                {
                    log_error(logger, "Error al deserializar el proceso desde la memoria");
                    break;
                }
                process_context->PC++;
                log_debug(logger, "Iniciando Decode");
                log_debug(logger, "Iniciando Execute...");

                // Checkear si hay interrupción
                log_debug(logger, "Iniciando CheckInterrupt...");
                if (process_context->interrupt_received)
                {
                    log_debug(logger, "Interrupción recibida. PID: %d", process_context->PID);
                    // Enviar PID y PC al kernel
                    send(socket_dispatch, &process_context->PID, sizeof(int), 0);
                    send(socket_dispatch, &process_context->PC, sizeof(int), 0);
                    log_debug(logger, "Enviando PID y PC al kernel");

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

                log_debug(logger, "La ejecuion ha terminado. PID: %d, PC: %d", process_context->PID, process_context->PC);
            }

            break; // Salir del loop principal
        }
    }

    static void _execute_instruction_cycle(struct t_cycle_process * process_context, t_log * logger)
    {
        sleep(20); // TODO: Remover o configurar apropiadamente

        log_debug(logger, "Corriendo el ciclo de ejecución...");

        // Fase FETCH
        if (_execute_fetch_phase(process_context, logger))
        {
            return; // Error en fetch
        }

        process_context->PC++;

        // Fases DECODE y EXECUTE
        log_debug(logger, "Iniciando Decode");
        log_debug(logger, "Iniciando Execute...");

        // Verificar interrupciones
        _check_and_handle_interrupts(process_context, logger);

        log_debug(logger, "La ejecucion ha terminado. PID: %d, PC: %d",
                  process_context->PID, process_context->PC);
    }

    static int _execute_fetch_phase(struct t_cycle_process * process_context, t_log * logger)
    {
        log_debug(logger, "Iniciando fetch...");

        // Enviar PID y PC a la memoria
        if (serialize_mem_process(process_context))
        {
            log_error(logger, "Error al serializar el proceso para la memoria");
            return -1;
        }

        if (deserialize_mem_process(process_context))
        {
            log_error(logger, "Error al deserializar el proceso desde la memoria");
            return -1;
        }

        return 0;
    }

    static void _check_and_handle_interrupts(struct t_cycle_process * process_context, t_log * logger)
    {
        log_debug(logger, "Iniciando CheckInterrupt...");

        if (process_context->interrupt_received)
        {
            log_debug(logger, "Interrupción recibida. PID: %d", process_context->PID);

            // Enviar PID y PC al kernel
            send(process_context->socket_dispatch, &process_context->PID, sizeof(int), 0);
            send(process_context->socket_dispatch, &process_context->PC, sizeof(int), 0);
            log_debug(logger, "Enviando PID y PC al kernel");

            // Actualizar estado de interrupción
            sem_wait(&sem_process_interrupt_received);
            process_context->interrupt_received = false;
            sem_post(&sem_process_interrupt_received);

            // Notificar que la interrupción fue atendida
            sem_post(&sem_interrupt_attended);
        }
        else
        {
            log_debug(logger, "No hay interrupción");
        }
    }

    static void _cleanup_cpu_resources(struct t_cycle_process * process_context,
                                       t_cpu_config * config, t_cpu_sockets * sockets,
                                       t_log * logger)
    {
        // Limpiar contexto de proceso
        if (process_context)
        {
            free(process_context);
        }

        // Cerrar sockets
        if (sockets->socket_dispatch != -1)
            close(sockets->socket_dispatch);
        if (sockets->socket_interrupt != -1)
            close(sockets->socket_interrupt);
        if (sockets->socket_memoria != -1)
            close(sockets->socket_memoria);

        // Destruir semáforos
        sem_destroy(&sem_interrupt_attended);
        sem_destroy(&sem_process_pid);
        sem_destroy(&sem_process_interrupt_received);

        // Liberar configuración
        if (config)
        {
            destruir_configuracion_cpu(config);
        }

        // Cerrar logger
        if (logger)
        {
            log_debug(logger, "CPU terminada correctamente");
            log_destroy(logger);
        }
    }

    // =============================================================================
    // DEFINICIÓN DE ESTRUCTURA AUXILIAR
    // =============================================================================

    typedef struct
    {
        int socket_dispatch;
        int socket_interrupt;
        int socket_memoria;
    } t_cpu_sockets;