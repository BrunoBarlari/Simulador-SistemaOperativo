#ifndef KERNEL_STRUCTURE_H_
#define KERNEL_STRUCTURE_H_

// ========== System Includes ==========
#include <stdint.h>
#include <time.h>
#include <pthread.h> // Para pthread_t

// ========== Commons Library ==========
#include <commons/collections/list.h>

// ========== Utils Library ==========
#include "../../utils/src/utils/utils.h" // Para timespec_diff_ns

// ========== Local Kernel Includes ==========
#include "../Include/process_structure.h"
#include "../Include/kernel_config.h"
#include "../Include/state_managment.h"

// ========== PCB Management Functions ==========

/**
 * @brief Creates and initializes a new Process Control Block
 *
 * Allocates memory and initializes all fields of a PCB structure including
 * process state, timing metrics, scheduling parameters, and I/O context.
 *
 * @param pseudocode_file Path to the process pseudocode file
 * @param size           Memory size requirement for the process
 * @param config         Kernel configuration for scheduling parameters
 * @param logger         Logger instance for PCB operations
 *
 * @return t_pcb* Pointer to newly created PCB, NULL on allocation failure
 *
 * @note Initializes process in NEW state with current timestamp
 * @note Sets up all scheduling and timing metrics to default values
 */
t_pcb *create_pcb(char *pseudocode_file, int size, t_kernel_config *config, t_log *logger);

/**
 * @brief Safely destroys a PCB and frees associated resources
 *
 * Performs cleanup operations including memory deallocation and logging
 * of final process metrics before destruction.
 *
 * @param pcb    PCB to destroy
 * @param logger Logger instance for cleanup operations
 *
 * @note Logs final process statistics before destruction
 * @note Handles NULL PCB pointers gracefully
 */
void destroy_pcb(t_pcb *pcb, t_log *logger);

// ========== Process Metrics Management ==========

/**
 * @brief Updates state transition counters for a process
 *
 * Increments appropriate counters based on current process state
 * for statistical tracking and scheduling algorithm optimization.
 *
 * @param pcb Process Control Block to update
 */
void update_state_metrics(t_pcb *pcb);

/**
 * @brief Updates timing metrics during state transitions
 *
 * Calculates time spent in previous state and updates cumulative
 * timing statistics for scheduling algorithm decisions.
 *
 * @param pcb       Process Control Block to update
 * @param old_state Previous process state for time calculation
 *
 * @note Updates burst time estimates for SJF/SRT algorithms
 * @note Maintains response time and turnaround time metrics
 */
void update_time_metrics(t_pcb *pcb, t_process_state old_state);

/**
 * @brief Logs comprehensive process metrics
 *
 * Outputs detailed statistics including state transitions, timing metrics,
 * and scheduling performance indicators for process analysis.
 *
 * @param pcb    Process Control Block to analyze
 * @param logger Logger instance for metrics output
 */
void print_pcb_metrics(t_pcb *pcb, t_log *logger);

// ========== Scheduling Algorithm Support ==========

/**
 * @brief Calculates estimated next CPU burst time
 *
 * Implements exponential averaging algorithm for burst time prediction
 * used by SJF and SRT scheduling algorithms.
 *
 * @param pcb    Process Control Block with historical data
 * @param config Kernel configuration with alpha parameter
 *
 * @return int Estimated next burst time in milliseconds
 *
 * @note Uses formula: τ(n+1) = α * t(n) + (1-α) * τ(n)
 * @note Critical for preemptive scheduling decisions
 */
int calculate_next_burst(t_pcb *pcb, t_kernel_config *config);

// ========== Utility Functions ==========

/**
 * @brief Converts process state enum to human-readable string
 *
 * @param state Process state enumeration value
 * @return const char* String representation of the state
 */
const char *process_state_to_string(t_process_state state);

/**
 * @brief Calculates nanosecond difference between timestamps
 *
 * High-precision time calculation for accurate scheduling metrics.
 *
 * @param start Starting timestamp
 * @param end   Ending timestamp
 * @return uint64_t Time difference in nanoseconds
 */
uint64_t timespec_diff_ns(struct timespec *start, struct timespec *end);

// ========== Private Helper Functions ==========

/**
 * @brief Initializes state transition counters
 * @param pcb Process Control Block to initialize
 */
static void _initialize_state_metrics(t_pcb *pcb);

/**
 * @brief Initializes timing measurement fields
 * @param pcb Process Control Block to initialize
 */
static void _initialize_time_metrics(t_pcb *pcb);

/**
 * @brief Initializes scheduling algorithm parameters
 * @param pcb    Process Control Block to initialize
 * @param config Kernel configuration with scheduling parameters
 */
static void _initialize_scheduling_fields(t_pcb *pcb, t_kernel_config *config);

/**
 * @brief Initializes suspension state management fields
 * @param pcb Process Control Block to initialize
 */
static void _initialize_suspension_fields(t_pcb *pcb);

/**
 * @brief Initializes I/O operation tracking fields
 * @param pcb Process Control Block to initialize
 */
static void _initialize_io_fields(t_pcb *pcb);

#endif /* KERNEL_STRUCTURE_H_ */
