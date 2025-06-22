#ifndef IO_CONNECTIONS_H
#define IO_CONNECTIONS_H

// ========== System Includes ==========
#include <stdbool.h>

// ========== Commons Library ==========
#include <commons/log.h>

// ========== Utils Library ==========
#include "../../utils/src/utils/utils.h"

// ========== I/O Connection Management Functions ==========

/**
 * @brief Handles incoming messages from kernel I/O subsystem
 *
 * Processes I/O operation requests from the kernel, managing device-specific
 * operations and timing simulation. Central function for I/O device simulation
 * and process blocking/completion coordination with the kernel.
 *
 * Message Types Handled:
 * - I/O operation requests from blocked processes
 * - Device timing and latency simulation commands
 * - Process unblocking notifications upon I/O completion
 * - Device status and availability queries
 *
 * @param logger        Logger instance for I/O operations
 * @param socket_kernel Kernel communication socket for message processing
 *
 * @note Runs continuously to handle kernel I/O requests
 * @note Implements device-specific timing and latency simulation
 * @note Critical for realistic I/O operation simulation
 * @note Coordinates with kernel for process state management (BLOCKED → READY)
 * @note Supports multiple concurrent I/O operations per device
 */
void handle_kernel_messages(t_log *logger, int socket_kernel);

#endif // IO_CONNECTIONS_H