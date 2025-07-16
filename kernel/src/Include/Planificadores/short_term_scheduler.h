#ifndef SHORT_TERM_SCHEDULER_H
#define SHORT_TERM_SCHEDULER_H

// ========== System Includes ==========
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <string.h>

#include <time.h>      // Para clock_gettime, struct timespec
#include <stdint.h>    // (opcional) Para uint64_t, uint32_t si los usás

// ========== Commons Library ==========
#include <commons/log.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>

// ========== Local Kernel Includes ==========
#include "Include/kernel_config.h"
#include "Include/kernel_structure.h"
#include "Include/state_managment.h"
#include "Include/process_structure.h"
#include "Include/Communication/cpu_connections_list.h"
#include "Include/Communication/KernelConnections.h"
#include "Include/Communication/KernelMessagSerialization.h"

// ========== Utils Includes ==========
#include "../../utils/src/utils/utils.h" // For op_code_t enum

// ================================================================================
// ESTRUCTURAS DE DATOS
// ================================================================================

/**
 * @brief Argumentos del hilo planificador de corto plazo
 *
 * Contiene todos los recursos necesarios para el funcionamiento del STS,
 * incluyendo configuración, estado del kernel, colas de procesos y conexiones CPU.
 */
typedef struct
{
    t_log *logger;                      ///< Logger para seguimiento de operaciones
    t_kernel_config *kernel_config;     ///< Configuración del kernel
    volatile bool *kernel_running_flag; ///< Flag de ejecución del kernel

    pthread_mutex_t *mutex_ready_queue; ///< Mutex para proteger cola READY
    t_queue *ready_queue;               ///< Cola de procesos listos (t_pcb*)

    pthread_mutex_t *mutex_cpu_list; ///< Mutex para lista de conexiones CPU
    t_list *cpu_connections_list;    ///< Lista de conexiones CPU (cpu_connection_t*)

    /// Mutex para proteger listas de PCB y estados individuales durante transiciones
    pthread_mutex_t *mutex_process_lists_and_pcbs;

    sem_t *sem_sts_trigger; ///< Semáforo de activación del ciclo STS
} sts_args_t;

// ================================================================================
// INTERFAZ PÚBLICA
// ================================================================================

/**
 * @brief Bucle principal del planificador de corto plazo
 *
 * Función principal que implementa el ciclo de planificación de corto plazo.
 * Maneja la selección y dispatch de procesos desde la cola READY hacia la CPU
 * según el algoritmo configurado (FIFO, SJF, SRT).
 *
 * Características:
 * - Espera activación mediante semáforo (trigger_sts_wait)
 * - Selecciona procesos según algoritmo configurado
 * - Gestiona comunicación con CPUs disponibles
 * - Mantiene coherencia de estados mediante state_management
 *
 * @param void_args Puntero a estructura sts_args_t con argumentos del planificador
 * @return NULL al finalizar la ejecución
 *
 * @note Función thread-safe que maneja sincronización interna
 * @note Se ejecuta hasta que kernel_running_flag se establezca en false
 */
void *short_term_scheduler_loop(void *void_args);

#endif // SHORT_TERM_SCHEDULER_H