#ifndef KERNEL_CONNECTIONS_H_
#define KERNEL_CONNECTIONS_H_

// ========== System Includes ==========
#include <string.h>

// ========== Commons Library ==========
#include <commons/log.h>
#include <commons/config.h>

// ========== Utils Library ==========
#include "utils/Server/include/server_connection.h"
#include "utils/Client/include/client_connection.h"
#include "utils/utils.h"

// ========== Local Kernel Includes ==========
#include "../kernel_config.h"
#include "KernelCommunicationProtocol.h"

// ========== Connection Management Structures ==========

/**
 * @brief Arguments structure for network listener threads
 *
 * Encapsulates the necessary context for each network listener thread,
 * allowing the kernel to handle multiple concurrent connections from
 * CPU modules, I/O devices, and other system components.
 */
typedef struct
{
  int socket_escucha; ///< Listening socket file descriptor
  t_log *logger;      ///< Logger instance for connection events

  // Future extension: connection-specific processors
  // void (*procesador_conexion)(void*); ///< Connection handler function pointer
} t_listener_args;

// ========== Server Management Functions ==========

/**
 * @brief Initializes all kernel server connections
 *
 * Establishes listening sockets for CPU dispatch, CPU interrupt, and I/O
 * communications. This function sets up the network infrastructure required
 * for inter-module communication in the operating system simulation.
 *
 * @param socket_cpu_dispatch  Output parameter for CPU dispatch socket
 * @param socket_cpu_interrupt Output parameter for CPU interrupt socket
 * @param socket_io           Output parameter for I/O operations socket
 *
 * @return uint8_t 0 on success, error code on failure
 *
 * @note Creates non-blocking listener sockets for concurrent handling
 * @note Each socket type serves a specific communication protocol
 * @note Essential for multi-module coordination in the OS simulator
 */
uint8_t generate_server_connections(int *socket_cpu_dispatch, int *socket_cpu_interrupt, int *socket_io);

/**
 * @brief Generic network listener thread routine
 *
 * Implements the main loop for handling incoming network connections.
 * This function runs in dedicated threads for each communication channel,
 * enabling concurrent processing of multiple system modules.
 *
 * @param arg Pointer to t_listener_args structure containing thread context
 * @return void* NULL on thread termination
 *
 * @note Runs continuously until system shutdown
 * @note Handles connection acceptance and delegation to protocol handlers
 * @note Implements graceful error handling and recovery
 */
void *listener_thread_routine(void *arg);

/**
 * @brief Starts the kernel's network server infrastructure
 *
 * Orchestrates the initialization of all network listeners and establishes
 * the communication backbone for the operating system simulation.
 *
 * @param logger Logger instance for server operations
 * @param config Kernel configuration with network parameters
 *
 * @return int 0 on successful startup, negative error code on failure
 *
 * @note Creates listener threads for each communication channel
 * @note Validates network configuration before startup
 * @note Essential prerequisite for inter-module communication
 */
int start_kernel_server(t_log *logger, t_kernel_config *config);

// ========== Client Connection Management ==========

/**
 * @brief Establishes connection to memory management module
 *
 * Creates and configures the client socket for communication with
 * the memory management subsystem, enabling process memory operations.
 *
 * @param logger Logger instance for connection tracking
 * @param config Kernel configuration with memory module parameters
 *
 * @return int Socket file descriptor on success, -1 on failure
 *
 * @note Critical for process admission and memory allocation
 * @note Implements connection retry logic for robustness
 * @note Required for Long-Term Scheduler memory queries
 */
int create_mem_socket(t_log *logger, t_kernel_config *config);

// ========== Socket Accessor Functions ==========

/**@{*/
/**
 * @brief Thread-safe socket accessor functions
 *
 * These functions provide global access to established socket connections
 * while maintaining thread safety for concurrent scheduler operations.
 *
 * @return int Socket file descriptor, -1 if not initialized
 *
 * @note Used by schedulers for inter-module communication
 * @note Implement lazy initialization for robustness
 * @note Critical for maintaining communication state consistency
 */
int get_cpu_dispatch_socket();  ///< Returns CPU dispatch communication socket
int get_cpu_interrupt_socket(); ///< Returns CPU interrupt communication socket
int get_io_socket();            ///< Returns I/O operations communication socket
int get_mem_socket();           ///< Returns memory management communication socket
/**@}*/

#endif /* KERNEL_CONNECTIONS_H_ */