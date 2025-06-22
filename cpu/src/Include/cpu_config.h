#ifndef CPU_CONFIG_H_
#define CPU_CONFIG_H_

// ========== System Includes ==========
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

// ========== Commons Library ==========
#include <commons/config.h>
#include <commons/log.h>

// ========== CPU Configuration Structure ==========

/**
 * @brief CPU module configuration parameters
 *
 * Contains all configurable parameters for CPU core operation including
 * network connectivity, memory management units (TLB/Cache), and performance
 * tuning parameters. Configuration is loaded at startup and remains immutable.
 */
typedef struct
{
    // ========== Memory Module Communication ==========
    char *IP_MEMORIA;     ///< Memory module IP address
    char *PUERTO_MEMORIA; ///< Memory module port number

    // ========== Kernel Communication ==========
    char *IP_KERNEL;               ///< Kernel module IP address
    char *PUERTO_KERNEL_DISPATCH;  ///< Kernel dispatch communication port
    char *PUERTO_KERNEL_INTERRUPT; ///< Kernel interrupt communication port

    // ========== Translation Lookaside Buffer (TLB) ==========
    char *ENTRADAS_TLB;  ///< Number of TLB entries for address translation
    char *REEMPLAZO_TLB; ///< TLB replacement algorithm (LRU/FIFO)

    // ========== Cache Memory Management ==========
    char *ENTRADAS_CACHE;  ///< Number of cache lines/entries
    char *REEMPLAZO_CACHE; ///< Cache replacement algorithm (LRU/FIFO)
    char *RETARDO_CACHE;   ///< Cache access delay simulation (ms)

    // ========== System Configuration ==========
    char *LOG_LEVEL; ///< Logging verbosity level

} t_cpu_config;

// ========== Configuration Management Functions ==========

/**
 * @brief Loads CPU configuration from file
 *
 * Parses configuration file and validates all required parameters for
 * CPU core operation. Performs validation of network parameters, cache
 * sizes, and replacement algorithm specifications.
 *
 * @param path   Path to CPU configuration file
 * @param logger Logger instance for configuration loading
 *
 * @return t_cpu_config* Populated configuration structure, NULL on failure
 *
 * @note All string values are dynamically allocated and must be freed
 * @note Validates TLB and cache entry counts for reasonable ranges
 * @note Verifies replacement algorithm names (LRU/FIFO)
 * @note Essential for proper CPU core initialization
 */
t_cpu_config *cargar_configuracion_cpu(const char *path, t_log *logger);

/**
 * @brief Safely destroys CPU configuration and frees resources
 *
 * Performs cleanup of all dynamically allocated strings and the
 * configuration structure itself. Prevents memory leaks during shutdown.
 *
 * @param config Configuration structure to destroy
 *
 * @note Handles NULL pointers gracefully
 * @note Ensures complete cleanup of configuration memory
 * @note Should be called during CPU module shutdown
 */
void destruir_configuracion_cpu(t_cpu_config *config);

#endif /* CPU_CONFIG_H_ */
