#ifndef CPU_CONNECTIONS_LIST_H_
#define CPU_CONNECTIONS_LIST_H_

// ========== System Includes ==========
#include <stdio.h>
#include <unistd.h>
#include <signal.h>

// ========== Commons Library ==========
#include <commons/log.h>
#include <commons/collections/list.h>

// ========== Utils Library ==========
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum

// ========== Local Kernel Includes ==========
#include "Include/process_structure.h"

// ========== CPU Connection Management Structures ==========

/**
 * @brief CPU core connection descriptor
 *
 * Represents a connected CPU core with both dispatch and interrupt channels.
 * Maintains process assignment state for load balancing and scheduling decisions.
 * Critical for multi-core process execution and Short-Term Scheduler operations.
 */
typedef struct
{
    // ========== Dispatch Channel ==========
    int dispatch_id;     ///< Unique identifier for dispatch connection
    int socket_dispatch; ///< Socket file descriptor for process dispatch

    // ========== Interrupt Channel ==========
    int interrupt_id;     ///< Unique identifier for interrupt connection
    int socket_interrupt; ///< Socket file descriptor for CPU interrupts

    // ========== Process Assignment ==========
    t_pcb *process_in_charge; ///< Currently executing process (NULL if idle)

} CPUs_conectadas_t;

// ========== CPU Connection Management Functions ==========

/**
 * @brief Initializes the global CPU connections list
 *
 * Sets up the data structure for tracking all connected CPU cores.
 * Must be called during kernel initialization before any CPU operations.
 *
 * @note Creates thread-safe list structure for concurrent access
 * @note Initializes synchronization primitives for CPU allocation
 * @note Essential prerequisite for multi-core scheduling
 */
void init_cpus_connected_list(void);

/**
 * @brief Manages CPU dispatch connection establishment
 *
 * Handles the registration and configuration of a CPU core's dispatch channel.
 * This channel is used for sending process execution requests to the CPU.
 *
 * @param cpu_id         Unique CPU core identifier
 * @param socket_dispatch Established dispatch socket file descriptor
 *
 * @note Updates global CPU connections list
 * @note Enables process dispatch to the registered CPU core
 * @note Critical for Short-Term Scheduler CPU allocation
 */
void manage_cpu_dispatch_connection(int cpu_id, int socket_dispatch);

/**
 * @brief Manages CPU interrupt connection establishment
 *
 * Handles the registration and configuration of a CPU core's interrupt channel.
 * This channel is used for preemption and process control signals.
 *
 * @param cpu_id           Unique CPU core identifier
 * @param socket_interrupt Established interrupt socket file descriptor
 *
 * @note Updates global CPU connections list
 * @note Enables preemptive scheduling for time-sharing algorithms
 * @note Essential for SRT (Shortest Remaining Time) algorithm implementation
 */
void manage_cpu_interrupt_connection(int cpu_id, int socket_interrupt);

/**
 * @brief Finds an available CPU core for process dispatch
 *
 * Searches the connected CPU list for an idle core that can accept
 * a new process for execution. Implements load balancing logic for
 * optimal CPU utilization across multiple cores.
 *
 * @return CPUs_conectadas_t* Pointer to available CPU descriptor, NULL if all busy
 *
 * @note Thread-safe operation with proper synchronization
 * @note Used by Short-Term Scheduler for process dispatch
 * @note Implements round-robin or load-balancing algorithm
 * @note Returns NULL when system is at full CPU capacity
 */
CPUs_conectadas_t *find_free_cpu(void);

// Future extension: CPU cleanup and disconnection management
// void cleanup_cpu_connection(int cpu_id);
// void remove_disconnected_cpu(int cpu_id);

#endif /* CPU_CONNECTIONS_LIST_H_ */