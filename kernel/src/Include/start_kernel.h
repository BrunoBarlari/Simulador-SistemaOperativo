#ifndef START_KERNEL_H
#define START_KERNEL_H

// ========== System Includes ==========
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>

// ========== Commons Library ==========
#include <commons/log.h>
#include <commons/config.h>

// ========== Local Kernel Includes ==========
#include "Include/kernel_config.h"
#include "Include/kernel_structure.h"
#include "Include/Communication/KernelConnections.h"
#include "Include/Planificadores/long_term_scheduler.h"
#include "Include/Planificadores/short_term_scheduler.h"
#include "Include/Planificadores/medium_term_scheduler.h"
#include "Include/state_managment.h"
#include "Include/Communication/cpu_connections_list.h"
#include "Include/Communication/io_connections_list.h"

// ================================================================================
// VARIABLES GLOBALES PARA CONTROL DE HILOS Y SINCRONIZACIÓN
// ================================================================================

extern pthread_t lts_thread_id, sts_thread_id, mts_thread_id;
extern lts_args_t lts_args;
extern sts_args_t sts_args;
extern mts_args_t mts_args;

extern sem_t sem_lts_start_signal;
extern sem_t global_sem_lts_trigger;
extern bool kernel_main_loop_running;

// ================================================================================
// INTERFAZ PÚBLICA
// ================================================================================

/**
 * @brief Inicia el sistema completo de planificación del Kernel
 *
 * Función principal que coordina la inicialización y arranque de todos los
 * componentes del sistema de planificación, incluyendo:
 * - Inicialización de semáforos y estructuras de datos
 * - Creación de procesos iniciales
 * - Arranque de los tres planificadores (LTS, STS, MTS)
 * - Gestión del ciclo de vida del sistema
 *
 * @param logger Logger para el seguimiento de operaciones
 * @param kernel_config Configuración del kernel con algoritmos y parámetros
 * @param initial_pseudocode_file Archivo de pseudocódigo para procesos iniciales
 * @param initial_process_size Tamaño en memoria de los procesos iniciales
 * @return EXIT_SUCCESS si la inicialización fue exitosa, EXIT_FAILURE en caso contrario
 *
 * @note Esta función bloquea hasta que todos los planificadores finalicen
 * @note Maneja automáticamente la limpieza de recursos al finalizar
 */
int start_kernel_scheduler(t_log *logger, t_kernel_config *kernel_config,
                           char *initial_pseudocode_file, int initial_process_size);

/**
 * @brief Bucle principal del kernel (función auxiliar para futuras expansiones)
 *
 * @param logger Logger para el seguimiento de operaciones
 * @param kernel_config Configuración del kernel
 */
void kernel_main_loop(t_log *logger, t_kernel_config *kernel_config);

#endif // START_KERNEL_H