#ifndef KERNEL_CONFIG_H_
#define KERNEL_CONFIG_H_

// ========== System Includes ==========
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>

// ========== Commons Library ==========
#include <commons/config.h>
#include <commons/log.h>

// ========== Kernel Configuration Structure ==========

/**
 * @brief Kernel configuration parameters loaded from config file
 *
 * Contains all configurable parameters for the operating system kernel
 * including network settings, scheduling algorithms, and system tuning parameters.
 *
 * Configuration is loaded at startup and remains immutable during execution
 * to ensure consistent system behavior across all components.
 */
typedef struct
{
    // ========== Network Configuration ==========
    char *IP_MEMORIA;               ///< Memory module IP address
    char *PUERTO_MEMORIA;           ///< Memory module port number
    char *PUERTO_ESCUCHA_DISPATCH;  ///< CPU dispatch listener port
    char *PUERTO_ESCUCHA_INTERRUPT; ///< CPU interrupt listener port
    char *PUERTO_ESCUCHA_IO;        ///< I/O module listener port

    // ========== Scheduling Algorithms ==========
    char *ALGORITMO_CORTO_PLAZO;     ///< Short-term scheduler algorithm (FIFO/SJF/SRT)
    char *ALGORITMO_INGRESO_A_READY; ///< Long-term scheduler algorithm (FIFO/PMCP)

    // ========== Scheduling Parameters ==========
    char *ALFA;               ///< Alpha parameter for exponential averaging (SJF/SRT)
    char *ESTIMACION_INICIAL; ///< Initial burst time estimate (milliseconds)
    char *TIEMPO_SUSPENSION;  ///< Process suspension timeout (milliseconds)

    // ========== System Configuration ==========
    char *LOG_LEVEL; ///< Logging verbosity level

} t_kernel_config;

// ========== Configuration Management Functions ==========

/**
 * @brief Loads kernel configuration from file
 *
 * Parses configuration file and validates all required parameters for
 * kernel operation. Performs type checking and range validation where applicable.
 *
 * @param path   Path to kernel configuration file
 * @param logger Logger instance for configuration loading
 *
 * @return t_kernel_config* Populated configuration structure, NULL on failure
 *
 * @note All string values are dynamically allocated and must be freed
 * @note Validates network port ranges and algorithm names
 * @note Logs detailed error information for invalid configurations
 */
t_kernel_config *cargar_configuracion_kernel(const char *path, t_log *logger);

/**
 * @brief Safely destroys kernel configuration and frees resources
 *
 * Performs cleanup of all dynamically allocated strings and the
 * configuration structure itself.
 *
 * @param config Configuration structure to destroy
 *
 * @note Handles NULL pointers gracefully
 * @note Ensures no memory leaks from configuration strings
 */
void destruir_configuracion_kernel(t_kernel_config *config);

// ========== Private Helper Functions ==========

/**
 * @brief Loads and validates all configuration values from file
 *
 * @param config_file    Commons config file handle
 * @param kernel_config  Target configuration structure
 * @param logger         Logger for validation errors
 *
 * @return bool true if all values loaded successfully, false otherwise
 */
static bool _load_all_config_values(t_config *config_file, t_kernel_config *kernel_config, t_log *logger);

/**
 * @brief Safely loads a string configuration value
 *
 * @param config_file Commons config file handle
 * @param key         Configuration key name
 * @param field       Target string field pointer
 * @param logger      Logger for loading errors
 *
 * @return bool true if value loaded successfully, false otherwise
 */
static bool _load_config_string(t_config *config_file, const char *key, char **field, t_log *logger);

#endif /* KERNEL_CONFIG_H_ */