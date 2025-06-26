#ifndef LONG_TERM_SCHEDULER_H_
#define LONG_TERM_SCHEDULER_H_

// ========== System Includes ==========
#include <stdio.h>
#include <pthread.h>
#include <semaphore.h>
#include <unistd.h>
#include <string.h>
#include <stdbool.h>

// ========== Commons Library ==========
#include <commons/log.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>

// ========== Local Kernel Includes ==========
#include "../kernel_config.h"
#include "../state_managment.h"
#include "../kernel_structure.h"
#include "../Communication/KernelConnections.h"

// ========== Utils Library ==========
#include "../../utils/src/utils/utils.h"

// ================================================================================
// ESTRUTURA DE ARGUMENTOS DEL PLANIFICADOR DE LARGO PLAZO
// ================================================================================

/**
 * @brief Estructura de argumentos para el hilo del Long-Term Scheduler (LTS)
 *
 * Contiene toda la información necesaria para que el LTS opere correctamente,
 * incluyendo configuración, sincronización y control de ejecución.
 */
typedef struct
{
    // ========== Configuración y Logging ==========
    t_log *logger;                  ///< Logger para tracking de operaciones del LTS
    t_kernel_config *kernel_config; ///< Configuración del kernel (algoritmos, etc.)

    // ========== Control de Ejecución ==========
    bool *kernel_running_flag; ///< Flag para controlar el bucle principal del LTS

    // ========== Semáforos de Control ==========
    sem_t *sem_lts_can_start;       ///< Semáforo para esperar señal de inicio (Enter)
    sem_t *sem_lts_trigger;         ///< Semáforo para activar ciclos del LTS
    sem_t *sem_ready_process_count; ///< Semáforo para contar procesos en READY (STS)

    // ========== Colas y Sincronización - NEW ==========
    t_queue *new_queue;               ///< Cola de procesos en estado NEW
    pthread_mutex_t *mutex_new_queue; ///< Mutex para acceso thread-safe a NEW
    sem_t *sem_process_in_new;        ///< Semáforo contador de procesos en NEW

    // ========== Colas y Sincronización - SUSP_READY ==========
    t_queue *susp_ready_queue;               ///< Cola de procesos en estado SUSP_READY
    pthread_mutex_t *mutex_susp_ready_queue; ///< Mutex para acceso thread-safe a SUSP_READY
    sem_t *sem_process_in_susp_ready;        ///< Semáforo contador de procesos en SUSP_READY

    // ========== Colas y Sincronización - READY ==========
    t_queue *ready_queue;               ///< Cola de procesos en estado READY
    pthread_mutex_t *mutex_ready_queue; ///< Mutex para acceso thread-safe a READY
    sem_t *sem_ready_process_available; ///< Semáforo para disponibilidad de procesos en READY

    // ========== Control de Multiprogramación ==========
    sem_t *sem_grado_multiprogramacion; ///< Semáforo para controlar grado de multiprogramación

} lts_args_t;

// ================================================================================
// FUNCIÓN PRINCIPAL DEL PLANIFICADOR DE LARGO PLAZO
// ================================================================================

/**
 * @brief Función principal del hilo del Long-Term Scheduler
 *
 * Implementa el bucle principal del planificador de largo plazo, que se encarga
 * de admitir procesos desde NEW y SUSP_READY hacia READY según el algoritmo
 * configurado y la disponibilidad de memoria.
 *
 * Algoritmos soportados:
 * - FIFO: First In, First Out
 * - PMCP: Proceso Más Chico Primero (basado en tamaño de memoria)
 *
 * @param args Puntero a estructura lts_args_t con toda la configuración necesaria
 * @return NULL al finalizar la ejecución del hilo
 *
 * @note Esta función debe ejecutarse en un hilo separado
 * @note El LTS coordina con el STS mediante semáforos para scheduling cooperativo
 * @note Maneja tanto procesos nuevos como procesos suspendidos listos
 */
void *long_term_scheduler_loop(void *args);

#endif /* LONG_TERM_SCHEDULER_H_ */