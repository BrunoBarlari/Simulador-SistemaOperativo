#ifndef CPU_MAIN_H
#define CPU_MAIN_H

// ========== System Includes ==========
#include <stdint.h>
#include <stdbool.h>
#include <semaphore.h>

// ========== Commons Library ==========
#include <commons/log.h>

// ========== Utils Library ==========
#include "utils/utils.h"

// ========== CPU Execution Context ==========

/**
 * @brief Process execution context for CPU core
 *
 * Contains all necessary information for process execution on a CPU core,
 * including process identification, execution state, communication channels,
 * and interrupt handling context. Central to the CPU simulation architecture.
 */
struct t_cycle_process
{
    // ========== Process Identification ==========
    uint32_t PID; ///< Process identifier being executed
    uint32_t PC;  ///< Program counter for instruction execution

    // ========== Communication Channels ==========
    uint32_t socket_memoria;   ///< Memory module communication socket
    uint32_t socket_dispatch;  ///< Kernel dispatch communication socket
    uint32_t socket_interrupt; ///< Kernel interrupt communication socket

    // ========== Execution Context ==========
    t_log *logger;           ///< Logger instance for CPU operations
    bool interrupt_received; ///< Interrupt signal flag for preemption
};

// ========== Global Synchronization Primitives ==========

/**
 * @brief Process identification synchronization semaphore
 *
 * Controls access to process identification during context switches
 * and execution state transitions. Critical for maintaining process
 * context consistency across CPU operations.
 */
extern sem_t sem_process_pid;

/**
 * @brief Interrupt reception synchronization semaphore
 *
 * Coordinates interrupt signal handling between kernel interrupt
 * requests and CPU execution cycles. Essential for preemptive
 * scheduling algorithm implementation (SRT).
 */
extern sem_t sem_process_interrupt_received;

/**
 * @brief Interrupt acknowledgment synchronization semaphore
 *
 * Ensures proper interrupt handling completion before proceeding
 * with next execution cycle. Maintains interrupt processing
 * consistency and prevents race conditions.
 */
extern sem_t sem_interrupt_attended;

#endif // CPU_MAIN_H