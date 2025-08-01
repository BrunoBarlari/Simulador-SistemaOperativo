#ifndef STATE_MANAGEMENT_H
#define STATE_MANAGEMENT_H

// ========== System Includes ==========
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <semaphore.h>

// ========== Commons Library ==========
#include <commons/collections/queue.h>
#include <commons/log.h>

// ========== Local Kernel Includes ==========
#include "../Include/process_structure.h"
#include "../Include/kernel_structure.h"
#include "../Include/Planificadores/medium_term_scheduler.h"

// ========== Queue Management Lifecycle ==========

/**
 * @brief Initializes all process state queues and synchronization primitives
 *
 * Creates and initializes queues for all process states (NEW, READY, EXEC,
 * BLOCKED, SUSP_READY, SUSP_BLOCKED, EXIT) along with their protective mutexes
 * and scheduling semaphores.
 *
 * @param logger Logger instance for initialization tracking
 *
 * @note Must be called before any process state operations
 * @note Creates all necessary synchronization primitives for thread-safe operations
 */
void initialize_state_queues_and_mutexes(t_log *logger);

/**
 * @brief Safely destroys all state queues and releases resources
 *
 * Performs cleanup of all queue structures, mutexes, and semaphores.
 * Logs any remaining processes before destruction.
 *
 * @param logger Logger instance for cleanup tracking
 *
 * @note Should be called during kernel shutdown
 * @note Handles cleanup of any remaining processes in queues
 */
void destroy_state_queues_and_mutexes(t_log *logger);

// ========== Process State Transitions ==========

/**
 * @brief Executes atomic process state transition
 *
 * Performs thread-safe state transition including timing metrics update,
 * queue management, and scheduler notification. Critical for maintaining
 * process state consistency across concurrent operations.
 *
 * @param pcb       Process Control Block to transition
 * @param new_state Target process state
 * @param logger    Logger instance for state change tracking
 *
 * @note Updates process timing metrics and scheduler statistics
 * @note Thread-safe operation using appropriate mutex protection
 * @note Triggers scheduler notifications when necessary
 */
void transition_state(t_pcb *pcb, t_process_state new_state, t_log *logger);

// ========== Process Registry Management ==========

/**
 * @brief Adds process to global PCB registry
 *
 * Maintains a master list of all processes in the system for
 * debugging, monitoring, and cleanup operations.
 *
 * @param pcb Process Control Block to register
 */
void add_to_pcb_list(t_pcb *pcb);
t_pcb *find_process_by_pid(uint32_t pid);

// ========== Queue Addition Operations ==========

/**@{*/
/** @brief Thread-safe process queue addition functions */
void add_to_new_queue(t_pcb *pcb, t_log *logger);
void add_to_ready_queue(t_pcb *pcb);
void add_to_ready_queue2(t_pcb *pcb);
void add_to_exec_queue(t_pcb *pcb);
void add_to_blocked_queue(t_pcb *pcb);
void add_to_susp_ready_queue(t_pcb *pcb);
void add_to_susp_blocked_queue(t_pcb *pcb);
void add_to_exit_queue(t_pcb *pcb, t_log *logger);

void print_ready_queue_pids();
void print_ready_queue_updated_value();
/**@}*/

// ========== Queue Extraction Operations ==========

/**@{*/
/** @brief Thread-safe FIFO process extraction from queues */
t_pcb *pop_from_new_queue(void);
t_pcb *pop_from_ready_queue(void);
t_pcb *pop_from_exec_queue(void);
t_pcb *pop_from_blocked_queue(void);
t_pcb *pop_from_susp_ready_queue(void);
t_pcb *pop_from_susp_blocked_queue(void);
t_pcb *pop_from_exit_queue(void);
/**@}*/

// ========== Queue Inspection Operations ==========

/**@{*/
/** @brief Non-destructive queue head inspection functions */
t_pcb *peek_from_new_queue(void);
t_pcb *peek_from_ready_queue(void);
t_pcb *peek_from_exec_queue(void);
t_pcb *peek_from_blocked_queue(void);
t_pcb *peek_from_susp_ready_queue(void);
t_pcb *peek_smallest_process_from_susp_ready_queue(void);

t_pcb *peek_smallest_cpu_time_from_ready_queue();
/**@}*/

// ========== Priority-Based Selection Operations ==========

/**@{*/
/**
 * @brief Shortest process selection for memory-aware scheduling
 *
 * These functions implement the PMCP (Proceso Más Chico Primero) algorithm
 * by selecting processes with the smallest memory footprint first.
 */
t_pcb *peek_smallest_process_from_new_queue(void);
t_pcb *peek_smallest_process_from_ready_queue(void);
t_pcb *pop_smallest_process_from_new_queue(void);
t_pcb *pop_smallest_process_from_ready_queue(void);
t_pcb *pop_smallest_process_from_susp_ready_queue(void);
/**@}*/

// ========== Queue State Verification ==========

/**@{*/
/** @brief Thread-safe queue emptiness check functions */
bool new_is_empty(void);
bool is_ready_queue_empty(void);
bool exec_is_empty(void);
bool blocked_is_empty(void);
bool susp_ready_is_empty(void);
bool susp_blocked_is_empty(void);
bool exit_is_empty(void);
/**@}*/

// ========== Scheduler Coordination ==========

/**@{*/
/**
 * @brief Inter-scheduler synchronization primitives
 *
 * These functions coordinate between Long-Term Scheduler (LTS),
 * Short-Term Scheduler (STS), and process lifecycle events.
 */
void trigger_lts_wait(void);           ///< Block LTS until activation signal
void trigger_lts_post(void);           ///< Signal LTS to begin scheduling cycle
void trigger_sts_wait(void);           ///< Block STS until process available
void trigger_sts_post(void);           ///< Signal STS for process dispatch
void trigger_process_ended_wait(void); ///< Wait for process termination
void trigger_process_ended_post(void); ///< Signal process termination event
/**@}*/

// ========== SRT Ready Queue Coordination ==========

/**@{*/
/**
 * @brief Coordination primitives for SRT algorithm
 *
 * These functions coordinate SRT algorithm when processes arrive at READY queue.
 * Used to implement preemptive shortest remaining time scheduling.
 */
void wait_ready_queue_updated(void); ///< Wait for ready queue update (SRT)
void post_ready_queue_updated(void); ///< Signal ready queue updated (SRT)
/**@}*/

// ========== Memory Management Coordination ==========

/**@{*/
/**
 * @brief Memory subsystem synchronization interface
 *
 * Coordinates with memory management module for process admission
 * and suspension based on memory availability.
 */
void post_sem_memory_space(void);                   ///< Signal memory space availability
void wait_sem_memory_space(void);                   ///< Wait for memory space response
void wait_sem_memory_free(void);                    ///< Wait for memory to become available
void post_sem_memory_free(void);                    ///< Signal memory has been freed
void set_global_memory_space(bool space_available); ///< Update memory status
bool get_global_memory_space(void);                 ///< Query current memory availability

void wait_free_cpus(void);
void post_free_cpus(void);
t_pcb *pop_smallest_cpu_time_from_ready_queue();
void remove_process_by_pid(uint32_t pid, t_log *logger);
void add_to_pcb_list(t_pcb *pcb);

/**@}*/

// ========== CPU Preemption Coordination ==========

/**@{*/
/**
 * @brief CPU preemption synchronization interface
 *
 * Coordinates preemption operations for SRT algorithm, ensuring
 * proper synchronization when processes are evicted from CPU.
 */
void wait_cpu_preemption_completed(void); ///< Wait for CPU to complete preemption
void post_cpu_preemption_completed(void); ///< Signal CPU preemption completed
/**@}*/

t_pcb *remove_from_new_queue_by_pid(int pid);
t_pcb *remove_from_ready_queue_by_pid(int pid);
t_pcb *remove_from_exec_queue_by_pid(int pid);
t_pcb *remove_from_blocked_queue_by_pid(int pid);
t_pcb *remove_from_susp_ready_queue_by_pid(int pid);
t_pcb *remove_from_susp_blocked_queue_by_pid(int pid);
t_pcb *remove_from_exit_queue_by_pid(int pid);

uint32_t resta_timespec_ms_u32(struct timespec *start, struct timespec *end);
/**@}*/

#endif // STATE_MANAGEMENT_H