#ifndef LONG_TERM_SCHEDULER_H_
#define LONG_TERM_SCHEDULER_H_

// ========== System Includes ==========
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>

// ========== Commons Library ==========
#include <commons/log.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>

// ========== Local Kernel Includes ==========
#include "../kernel_config.h"
#include "./Include/state_managment.h"
#include "Include/kernel_structure.h"
#include "Include/Communication/KernelConnections.h"

// ========== Utils Library ==========
#include "../../utils/src/utils/utils.h" // Para op_code_t enum

// ========== Long-Term Scheduler Configuration ==========

/**
 * @brief Arguments structure for the Long-Term Scheduler thread
 *
 * The LTS manages process admission from NEW to READY state based on
 * memory availability and admission algorithms (FIFO/PMCP). It coordinates
 * with the memory management module and Medium-Term Scheduler.
 *
 * Key Responsibilities:
 * - Process admission control from NEW → READY
 * - Memory space verification before admission
 * - Coordination with suspended process queues
 * - Implementation of admission algorithms (FIFO, PMCP)
 */
typedef struct
{
    // ========== Core Scheduler Context ==========
    t_log *logger;                  ///< Logger instance for LTS operations
    t_kernel_config *kernel_config; ///< Kernel configuration parameters
    bool *kernel_running_flag;      ///< Controls main scheduler loop lifecycle

    // ========== Scheduler Synchronization ==========
    sem_t *sem_lts_can_start;       ///< Startup synchronization (Enter key)
    sem_t *sem_lts_trigger;         ///< LTS activation signal
    sem_t *sem_ready_process_count; ///< READY queue process counter for STS

    // ========== NEW Queue Management ==========
    t_queue *new_queue;               ///< Queue of processes awaiting admission
    pthread_mutex_t *mutex_new_queue; ///< NEW queue protection mutex
    sem_t *sem_process_in_new;        ///< NEW queue process counter

    // ========== SUSP_READY Queue Management ==========
    t_queue *susp_ready_queue;               ///< Queue of suspended ready processes
    pthread_mutex_t *mutex_susp_ready_queue; ///< SUSP_READY queue protection mutex
    sem_t *sem_process_in_susp_ready;        ///< SUSP_READY queue process counter

    // ========== READY Queue Interface ==========
    t_queue *ready_queue;               ///< READY queue for admitted processes
    pthread_mutex_t *mutex_ready_queue; ///< READY queue protection mutex
    sem_t *sem_ready_process_available; ///< READY queue availability signal

    // ========== Multiprogramming Control ==========
    sem_t *sem_grado_multiprogramacion; ///< Multiprogramming degree limiter

} lts_args_t;

// ========== Function Declarations ==========

/**
 * @brief Main loop for the Long-Term Scheduler thread
 *
 * Implements the core admission control logic that manages the transition
 * of processes from NEW to READY state based on memory availability and
 * configured admission algorithms.
 *
 * Algorithm Support:
 * - FIFO: First-In-First-Out admission order
 * - PMCP: Proceso Más Chico Primero (smallest process first)
 *
 * Key Operations:
 * - Memory space verification through memory module communication
 * - Process admission based on available memory
 * - Coordination with Medium-Term Scheduler for suspended processes
 * - Scheduler activation cascading for optimal throughput
 *
 * @param args Pointer to lts_args_t structure containing scheduler context
 * @return void* NULL on normal termination, used for pthread compatibility
 *
 * @note Blocks on startup until Enter key signal is received
 * @note Coordinates with memory module for space availability
 * @note Triggers Short-Term Scheduler when processes are admitted
 * @note Handles graceful shutdown when kernel_running_flag becomes false
 */
void *long_term_scheduler_loop(void *args);

#endif /* LONG_TERM_SCHEDULER_H_ */