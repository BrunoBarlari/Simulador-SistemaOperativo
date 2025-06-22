#ifndef IO_CONFIG_H_
#define IO_CONFIG_H_

// ========== System Includes ==========
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ========== Commons Library ==========
#include <commons/config.h>
#include <commons/log.h>

// ========== I/O Module Configuration Structure ==========

/**
 * @brief I/O module configuration parameters
 *
 * Contains all configurable parameters for I/O device simulation including
 * kernel communication settings and system logging configuration.
 * The I/O module simulates various peripheral devices and their timing
 * characteristics for realistic system behavior.
 */
typedef struct
{
    // ========== Kernel Communication ==========
    char *IP_KERNEL;     ///< Kernel module IP address for connection
    char *PUERTO_KERNEL; ///< Kernel module port for I/O operations

    // ========== System Configuration ==========
    char *LOG_LEVEL; ///< Logging verbosity level for I/O operations

} t_io_config;

// ========== Configuration Management Functions ==========

/**
 * @brief Loads I/O module configuration from file
 *
 * Parses configuration file and validates all required parameters for
 * I/O device simulation. Performs validation of network parameters
 * and logging configuration for proper I/O module operation.
 *
 * @param path   Path to I/O configuration file
 * @param logger Logger instance for configuration loading
 *
 * @return t_io_config* Populated configuration structure, NULL on failure
 *
 * @note All string values are dynamically allocated and must be freed
 * @note Validates kernel connection parameters for network accessibility
 * @note Essential for I/O device registration with kernel
 * @note Critical for process I/O operation simulation
 */
t_io_config *cargar_configuracion_io(const char *path, t_log *logger);

/**
 * @brief Safely destroys I/O configuration and frees resources
 *
 * Performs cleanup of all dynamically allocated strings and the
 * configuration structure itself. Prevents memory leaks during shutdown.
 *
 * @param config Configuration structure to destroy
 *
 * @note Handles NULL pointers gracefully
 * @note Ensures complete cleanup of configuration memory
 * @note Should be called during I/O module shutdown
 */
void destruir_configuracion_io(t_io_config *config);

#endif /* IO_CONFIG_H_ */