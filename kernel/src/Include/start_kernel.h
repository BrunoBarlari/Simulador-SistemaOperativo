#ifndef START_KERNEL_H
#define START_KERNEL_H

// ========== System Includes ==========
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h> // Para sem_t, sem_init, sem_post, sem_destroy

// ========== Commons Library ==========
#include <commons/log.h>
#include <commons/config.h>

// ========== Local Kernel Includes ==========
#include "Include/kernel_config.h"
#include "Include/kernel_structure.h"
#include "Include/state_managment.h"

// ========== Communication Layer ==========
#include "Include/Communication/KernelConnections.h"

// ========== Scheduler Components ==========
#include "Include/Planificadores/long_term_scheduler.h"
#include "Include/Planificadores/short_term_scheduler.h"
#include "Include/Planificadores/medium_term_scheduler.h"

// ========== Function Declarations ==========

/**
 * @brief Initializes and starts the kernel scheduler subsystem
 *
 * This function orchestrates the initialization of all three scheduling levels
 * (Long-Term, Short-Term, and Medium-Term schedulers) and establishes the
 * initial process context for the operating system simulation.
 *
 * @param logger              Logger instance for kernel operations
 * @param kernel_config       Kernel configuration parameters
 * @param initial_pseudocode_file Path to the initial process pseudocode
 * @param initial_process_size    Memory size requirement for initial process
 *
 * @return int 0 on successful initialization, negative error code on failure
 *
 * @note This function must be called before any scheduling operations begin
 * @note Creates and initializes all necessary synchronization primitives
 */
int start_kernel_scheduler(t_log *logger, t_kernel_config *kernel_config,
                           char *initial_pseudocode_file, int initial_process_size);

/**
 * @brief Main execution loop for the kernel
 *
 * Implements the core kernel runtime loop that coordinates between all
 * subsystems including schedulers, memory management, and I/O operations.
 * This function runs continuously until system shutdown is requested.
 *
 * @param logger        Logger instance for kernel operations
 * @param kernel_config Kernel configuration parameters
 *
 * @note This function blocks until kernel shutdown
 * @note Handles graceful cleanup of all kernel resources on termination
 */
void kernel_main_loop(t_log *logger, t_kernel_config *kernel_config);

#endif // START_KERNEL_H