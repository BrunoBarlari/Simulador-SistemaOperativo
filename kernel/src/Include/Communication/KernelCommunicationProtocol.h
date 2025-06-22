#ifndef KERNEL_COMMUNICATION_PROTOCOL_H_
#define KERNEL_COMMUNICATION_PROTOCOL_H_

// ========== System Includes ==========
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <semaphore.h>

// ========== Commons Library ==========
#include <commons/log.h>

// ========== Utils Library ==========
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum

// ========== Local Kernel Includes ==========
#include "Include/kernel_config.h"
#include "Include/kernel_structure.h"
#include "Include/state_managment.h"

// ========== Communication Components ==========
#include "Include/Communication/KernelConnections.h"
#include "Include/Communication/KernelMessagSerialization.h"
#include "Include/Communication/cpu_connections_list.h"
#include "Include/Communication/io_connections_list.h"
#include "Include/Communication/Kernel_keyboard_signal_handlers.h"

// ========== Scheduler Integration ==========
#include "Include/Planificadores/long_term_scheduler.h"

// ========== Signal Management Functions ==========

/**
 * @brief Configures kernel signal handlers for graceful shutdown
 *
 * Establishes signal handlers for SIGINT, SIGTERM, and other system signals
 * to ensure proper cleanup of kernel resources during shutdown sequences.
 * Critical for maintaining system integrity during unexpected termination.
 *
 * @param logger Logger instance for signal handling events
 *
 * @return int 0 on successful setup, -1 on configuration failure
 *
 * @note Handles keyboard interrupts (Ctrl+C) for graceful shutdown
 * @note Prevents resource leaks during abnormal termination
 * @note Integrates with process cleanup and memory deallocation
 */
int setup_signal_handlers(t_log *logger);

/**
 * @brief Waits for system shutdown signal
 *
 * Blocks the main kernel thread until a termination signal is received,
 * providing a clean synchronization point for kernel lifecycle management.
 *
 * @note Typically called from main kernel loop
 * @note Enables graceful shutdown coordination across all modules
 * @note Works in conjunction with signal handlers for clean termination
 */
void wait_for_exit_signal(void);

// ========== Connection Processing Functions ==========

/**
 * @brief Main connection processing routine for kernel communications
 *
 * Implements the core message processing logic for handling communications
 * from CPU modules, I/O devices, memory management, and other system components.
 * This function dispatches incoming messages to appropriate handlers based on
 * operation codes and maintains protocol state consistency.
 *
 * Message Types Handled:
 * - CPU dispatch requests and responses
 * - CPU interrupt notifications
 * - I/O operation completions
 * - Memory allocation/deallocation requests
 * - Process state synchronization messages
 *
 * @param args Void pointer to communication context structure
 *
 * @note Runs in dedicated threads for each communication channel
 * @note Implements protocol versioning and error recovery
 * @note Maintains message ordering and delivery guarantees
 * @note Critical for inter-module coordination and system consistency
 */
void process_kernel_connections(void *args);

#endif /* KERNEL_COMMUNICATION_PROTOCOL_H_ */