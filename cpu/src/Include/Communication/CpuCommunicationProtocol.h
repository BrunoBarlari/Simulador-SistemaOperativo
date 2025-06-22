#ifndef CPU_COMMUNICATION_PROTOCOL_H_
#define CPU_COMMUNICATION_PROTOCOL_H_

// ========== System Includes ==========
#include <stdbool.h>
#include <stddef.h>

// ========== Commons Library ==========
#include <commons/log.h>

// ========== Utils Library ==========
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum

// ========== Local CPU Includes ==========
#include "../cpu_main.h"
#include "../cpu_config.h"

// ========== Protocol Message Handling Functions ==========

/**
 * @brief Processes incoming kernel dispatch messages
 *
 * Handles process execution requests from the kernel's Short-Term Scheduler,
 * implementing the CPU core's side of the dispatch protocol.
 *
 * @param process_context CPU execution context to update
 * @param logger         Logger instance for protocol events
 *
 * @return bool true if message processed successfully, false on protocol error
 *
 * @note Central function for receiving process execution requests
 * @note Implements protocol handshaking and error recovery
 * @note Critical for CPU core integration with kernel scheduler
 */
bool handle_kernel_dispatch_message(struct t_cycle_process *process_context, t_log *logger);

/**
 * @brief Processes kernel interrupt signals
 *
 * Handles preemption and control signals from the kernel for
 * time-sharing scheduling algorithms and process management.
 *
 * @param process_context Current process execution context
 * @param logger         Logger instance for interrupt events
 *
 * @return bool true if interrupt handled successfully, false on error
 *
 * @note Essential for preemptive scheduling support (SRT algorithm)
 * @note Implements low-latency interrupt processing
 * @note Critical for maintaining scheduling timing guarantees
 */
bool handle_kernel_interrupt_message(struct t_cycle_process *process_context, t_log *logger);

/**
 * @brief Processes memory module responses
 *
 * Handles instruction fetch responses and memory operation results
 * from the memory management subsystem during CPU execution cycles.
 *
 * @param process_context Process execution context
 * @param logger         Logger instance for memory operations
 *
 * @return bool true if memory response processed, false on memory error
 *
 * @note Critical for instruction fetch and data access operations
 * @note Handles TLB misses and cache operations
 * @note Essential for realistic memory hierarchy simulation
 */
bool handle_memory_response_message(struct t_cycle_process *process_context, t_log *logger);

// ========== Protocol Initialization Functions ==========

/**
 * @brief Initializes CPU communication protocols
 *
 * Sets up protocol handlers and establishes communication channels
 * with kernel and memory modules. Must be called during CPU startup.
 *
 * @param config CPU configuration with communication parameters
 * @param logger Logger instance for initialization tracking
 *
 * @return bool true if protocols initialized successfully, false on failure
 *
 * @note Essential prerequisite for CPU core operation
 * @note Establishes all necessary communication channels
 * @note Implements protocol version negotiation
 */
bool initialize_cpu_protocols(t_cpu_config *config, t_log *logger);

/**
 * @brief Gracefully shuts down CPU communication protocols
 *
 * Closes communication channels and performs cleanup of protocol
 * resources during CPU core shutdown.
 *
 * @param logger Logger instance for shutdown tracking
 *
 * @note Ensures clean resource cleanup during shutdown
 * @note Prevents communication resource leaks
 * @note Should be called during CPU core termination
 */
void shutdown_cpu_protocols(t_log *logger);

#endif /* CPU_COMMUNICATION_PROTOCOL_H_ */