#ifndef CPU_CONNECTIONS_H_
#define CPU_CONNECTIONS_H_

// ========== Commons Library ==========
#include <commons/log.h>

// ========== Local CPU Includes ==========
#include "../cpu_config.h"

// ========== CPU Communication Establishment Functions ==========

/**
 * @brief Establishes connection to kernel dispatch channel
 *
 * Creates and configures the client socket for communication with the
 * kernel's process dispatch subsystem. This channel receives process
 * execution requests and context information from the Short-Term Scheduler.
 *
 * @param logger Logger instance for connection tracking
 * @param config CPU configuration with kernel connection parameters
 *
 * @return int Socket file descriptor on success, -1 on connection failure
 *
 * @note Critical for receiving process execution requests from STS
 * @note Implements connection retry logic with exponential backoff
 * @note Essential for CPU core registration with kernel scheduler
 * @note Maintains persistent connection for process dispatch operations
 */
int connect_to_kernel_dispatch(t_log *logger, t_cpu_config *config);

/**
 * @brief Establishes connection to kernel interrupt channel
 *
 * Creates and configures the client socket for receiving interrupt signals
 * from the kernel. This channel handles preemption requests for time-sharing
 * scheduling algorithms (SRT) and process control signals.
 *
 * @param logger Logger instance for connection tracking
 * @param config CPU configuration with kernel interrupt parameters
 *
 * @return int Socket file descriptor on success, -1 on connection failure
 *
 * @note Essential for preemptive scheduling algorithm support (SRT)
 * @note Enables real-time process control and context switching
 * @note Implements low-latency interrupt handling for responsive scheduling
 * @note Critical for maintaining scheduling algorithm timing guarantees
 */
int connect_to_kernel_interrupt(t_log *logger, t_cpu_config *config);

/**
 * @brief Establishes connection to memory management module
 *
 * Creates and configures the client socket for communication with the
 * memory management subsystem. This channel handles memory access requests,
 * TLB operations, and cache management during instruction execution.
 *
 * @param logger Logger instance for connection tracking
 * @param config CPU configuration with memory module parameters
 *
 * @return int Socket file descriptor on success, -1 on connection failure
 *
 * @note Critical for instruction fetch and data access operations
 * @note Supports virtual memory translation and cache coherency
 * @note Enables TLB miss handling and page fault processing
 * @note Essential for realistic memory hierarchy simulation
 */
int connect_to_memory(t_log *logger, t_cpu_config *config);

#endif /* CPU_CONNECTIONS_H_ */