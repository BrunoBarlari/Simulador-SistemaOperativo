#ifndef MEMORY_CONFIG_H_
#define MEMORY_CONFIG_H_

// ========== System Includes ==========
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

// ========== Commons Library ==========
#include <commons/config.h>
#include <commons/log.h>

// ========== Memory Module Configuration Structure ==========

/**
 * @brief Memory management module configuration parameters
 *
 * Contains all configurable parameters for memory management including
 * physical memory size, virtual memory configuration, paging parameters,
 * and swap file management. Configuration defines the memory hierarchy
 * architecture for the operating system simulation.
 */
typedef struct
{
    // ========== Network Configuration ==========
    char *PUERTO_ESCUCHA; ///< Listening port for memory requests

    // ========== Physical Memory Configuration ==========
    char *TAM_MEMORIA; ///< Total physical memory size in bytes
    char *TAM_PAGINA;  ///< Page size in bytes for virtual memory

    // ========== Virtual Memory Configuration ==========
    char *ENTRADAS_POR_TABLA; ///< Page table entries per table level
    char *CANTIDAD_NIVELES;   ///< Number of page table levels (multi-level paging)

    // ========== Memory Timing Configuration ==========
    char *RETARDO_MEMORIA; ///< Memory access delay simulation (ms)
    char *RETARDO_SWAP;    ///< Swap file access delay simulation (ms)

    // ========== Swap File Configuration ==========
    char *PATH_SWAPFILE; ///< Path to swap file for virtual memory

    // ========== System Configuration ==========
    char *LOG_LEVEL; ///< Logging verbosity level
    char *DUMP_PATH; ///< Path for memory dump operations

} t_memory_config;

// ========== Configuration Management Functions ==========

/**
 * @brief Loads memory module configuration from file
 *
 * Parses configuration file and validates all required parameters for
 * memory management operation. Performs validation of memory sizes,
 * page table configuration, and file path accessibility.
 *
 * @param path   Path to memory configuration file
 * @param logger Logger instance for configuration loading
 *
 * @return t_memory_config* Populated configuration structure, NULL on failure
 *
 * @note All string values are dynamically allocated and must be freed
 * @note Validates memory sizes for reasonable ranges and alignment
 * @note Verifies swap file path accessibility and permissions
 * @note Essential for proper memory subsystem initialization
 */
t_memory_config *cargar_configuracion_memoria(const char *path, t_log *logger);

/**
 * @brief Safely destroys memory configuration and frees resources
 *
 * Performs cleanup of all dynamically allocated strings and the
 * configuration structure itself. Prevents memory leaks during shutdown.
 *
 * @param config Configuration structure to destroy
 *
 * @note Handles NULL pointers gracefully
 * @note Ensures complete cleanup of configuration memory
 * @note Should be called during memory module shutdown
 */
void destruir_configuracion_memoria(t_memory_config *config);

#endif /* MEMORY_CONFIG_H_ */