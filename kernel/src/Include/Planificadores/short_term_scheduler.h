#ifndef SHORT_TERM_SCHEDULER_H
#define SHORT_TERM_SCHEDULER_H

// ========== System Includes ==========
#include <pthread.h>
#include <semaphore.h>

// ========== Commons Library ==========
#include <commons/log.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>

// ========== Local Kernel Includes ==========
#include "Include/kernel_config.h"
#include "Include/kernel_structure.h"
#include "Include/state_managment.h"
#include "Include/process_structure.h"

// ========== Communication Layer ==========
#include "Include/Communication/cpu_connections_list.h"
#include "Include/Communication/KernelConnections.h"
#include "Include/Communication/KernelMessagSerialization.h"

// ========== Utils Library ==========
#include "../../utils/src/utils/utils.h" // For op_code_t enum

// ========== Short-Term Scheduler Configuration ==========

/**
 * @brief Arguments structure for the Short-Term Scheduler thread
 *
 * The STS implements CPU scheduling algorithms (FIFO, SJF, SRT) and manages
 * the dispatch of processes from READY to EXEC state. It coordinates with
 * available CPU cores and handles preemption for time-sharing algorithms.
 *
 * Key Responsibilities:
 * - CPU scheduling algorithm implementation (FIFO/SJF/SRT)
 * - Process dispatch to available CPU cores
 * - Preemption management for time-sharing algorithms
 * - CPU resource allocation and load balancing
 */
typedef struct
{
    // ========== Core Scheduler Context ==========
    t_log *logger;                      ///< Logger instance for STS operations
    t_kernel_config *kernel_config;     ///< Kernel configuration parameters
    volatile bool *kernel_running_flag; ///< Global kernel execution control flag

    // ========== READY Queue Management ==========
    pthread_mutex_t *mutex_ready_queue; ///< READY queue protection mutex
    t_queue *ready_queue;               ///< Queue of processes ready for execution (t_pcb*)

    // ========== CPU Resource Management ==========
    pthread_mutex_t *mutex_cpu_list; ///< CPU connections list protection mutex
    t_list *cpu_connections_list;    ///< List of available CPU connections (cpu_connection_t*)

    // ========== Process State Synchronization ==========
    pthread_mutex_t *mutex_process_lists_and_pcbs; ///< PCB state transition protection mutex

    // ========== Scheduler Activation Control ==========
    sem_t *sem_sts_trigger; ///< STS activation semaphore

} sts_args_t;

// ========== Function Declarations ==========

/**
 * @brief Main loop for the Short-Term Scheduler thread
 *
 * Implements the core CPU scheduling logic that selects processes from
 * the READY queue and dispatches them to available CPU cores based on
 * the configured scheduling algorithm.
 *
 * Supported Algorithms:
 * - FIFO: First-In-First-Out scheduling
 * - SJF: Shortest Job First (non-preemptive)
 * - SRT: Shortest Remaining Time First (preemptive)
 *
 * Key Operations:
 * - Process selection based on scheduling algorithm
 * - CPU core allocation and load balancing
 * - Process context dispatch to CPU modules
 * - Preemption handling for time-sharing algorithms
 * - Coordination with I/O and memory management
 *
 * Activation Triggers:
 * - Process transition to READY state
 * - CPU core becomes available
 * - Preemption timer expiration (SRT algorithm)
 *
 * @param void_args Pointer to sts_args_t structure containing scheduler context
 * @return void* NULL on normal termination, used for pthread compatibility
 *
 * @note Blocks until READY queue has processes and CPU cores are available
 * @note Handles multi-core CPU allocation and process distribution
 * @note Implements burst time estimation for SJF/SRT algorithms
 * @note Coordinates with CPU modules through serialized message protocol
 */
void *short_term_scheduler_loop(void *void_args);

#endif // SHORT_TERM_SCHEDULER_H