#ifndef MEDIUM_TERM_SCHEDULER_H_
#define MEDIUM_TERM_SCHEDULER_H_

// ========== System Includes ==========
#include <commons/log.h>
#include <stdbool.h>
#include <pthread.h>
#include <semaphore.h>

// ========== Local Includes ==========
#include "../kernel_config.h" // Para t_kernel_config y t_log

// ========== Forward Declarations ==========
// Otros includes necesarios

// ========== Type Definitions ==========

/**
 * @brief Arguments structure for the Medium-Term Scheduler thread
 *
 * This structure encapsulates all the necessary parameters and resources
 * required by the Medium-Term Scheduler to manage process suspension and
 * resumption between different memory states (BLOCKED ↔ SUSP_BLOCKED,
 * READY ↔ SUSP_READY).
 *
 * The MTS is responsible for memory management optimization by moving
 * processes to suspended states when memory pressure is high.
 */
typedef struct
{
    // ========== Core Scheduler Context ==========
    t_log *logger;                  ///< Logger instance for MTS operations
    t_kernel_config *kernel_config; ///< Kernel configuration parameters
    bool *kernel_running_flag;      ///< Controls the main scheduler loop lifecycle

    // ========== Process Queue Management ==========
    // Punteros a colas (BLOCKED, SUSP_BLOCKED, SUSP_READY), mutexes y semáforos necesarios
    // Ejemplo:
    // t_queue            *blocked_queue;       ///< Queue of processes waiting for I/O
    // t_queue            *susp_blocked_queue;  ///< Queue of suspended blocked processes
    // t_queue            *susp_ready_queue;    ///< Queue of suspended ready processes

    // ========== Synchronization Primitives ==========
    // pthread_mutex_t    *mutex_blocked_queue;    ///< Protects BLOCKED queue operations
    // pthread_mutex_t    *mutex_susp_blocked;     ///< Protects SUSP_BLOCKED queue operations
    // pthread_mutex_t    *mutex_susp_ready;       ///< Protects SUSP_READY queue operations

    // ========== Scheduling Signals ==========
    // sem_t              *sem_process_suspended;  ///< Signals when a process needs suspension
    // sem_t              *sem_memory_available;   ///< Signals when memory becomes available
    // sem_t              *sem_mts_activation;     ///< Controls MTS activation cycles

} mts_args_t;

// ========== Function Declarations ==========

/**
 * @brief Main loop for the Medium-Term Scheduler thread
 *
 * This function implements the core logic of the Medium-Term Scheduler,
 * which manages memory optimization through process suspension and resumption.
 *
 * Key responsibilities:
 * - Monitor memory pressure and availability
 * - Suspend processes from BLOCKED → SUSP_BLOCKED when memory is scarce
 * - Resume processes from SUSP_BLOCKED → BLOCKED when memory is available
 * - Manage SUSP_READY → READY transitions based on memory availability
 * - Coordinate with Long-Term and Short-Term schedulers
 *
 * @param args Pointer to mts_args_t structure containing scheduler context
 * @return void* NULL on normal termination, used for pthread compatibility
 *
 * @note This function runs in its own thread and continues until
 *       kernel_running_flag is set to false
 * @note All queue operations must be properly synchronized using the
 *       provided mutex structures
 */
void *medium_term_scheduler_loop(void *args);

#endif /* MEDIUM_TERM_SCHEDULER_H_ */