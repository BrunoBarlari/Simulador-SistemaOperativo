#ifndef PROCESS_STRUCTURE_H_
#define PROCESS_STRUCTURE_H_

// ========== System Includes ==========
#include <stdint.h>
#include <time.h>
#include <pthread.h> // Para pthread_t

// ========== Commons Library ==========
#include <commons/collections/list.h>

// ========== Process State Definitions ==========

/**
 * @brief Process state enumeration following 7-state model
 *
 * Represents all possible states in the operating system's process lifecycle,
 * implementing the classic 7-state process model with suspension capabilities.
 *
 * State Transitions:
 * NEW → READY → EXEC → {BLOCKED, EXIT}
 * BLOCKED → {READY, SUSP_BLOCKED}
 * READY ↔ SUSP_READY
 * BLOCKED ↔ SUSP_BLOCKED
 */
typedef enum
{
    NEW,          ///< Process created, waiting for admission to READY
    READY,        ///< Process ready for CPU scheduling
    EXEC,         ///< Process currently executing on CPU
    BLOCKED,      ///< Process waiting for I/O or resource completion
    SUSP_READY,   ///< Ready process suspended to secondary storage
    SUSP_BLOCKED, ///< Blocked process suspended to secondary storage
    EXIT          ///< Process terminated, awaiting cleanup
} t_process_state;

// ========== Process Metrics Structures ==========

/**
 * @brief State transition counters for process analytics
 *
 * Tracks the number of times a process has entered each state,
 * useful for scheduling algorithm analysis and system performance metrics.
 */
typedef struct
{
    int new_count;          ///< Times process entered NEW state
    int ready_count;        ///< Times process entered READY state
    int exec_count;         ///< Times process entered EXEC state
    int blocked_count;      ///< Times process entered BLOCKED state
    int susp_ready_count;   ///< Times process entered SUSP_READY state
    int susp_blocked_count; ///< Times process entered SUSP_BLOCKED state
    int exit_count;         ///< Times process entered EXIT state
} t_state_metrics;

/**
 * @brief Cumulative time spent in each process state
 *
 * High-precision timing metrics for calculating response time,
 * turnaround time, and other scheduling performance indicators.
 * All times stored in nanoseconds for maximum precision.
 */
typedef struct
{
    uint64_t new_time;          ///< Cumulative time in NEW state (ns)
    uint64_t ready_time;        ///< Cumulative time in READY state (ns)
    uint64_t exec_time;         ///< Cumulative time in EXEC state (ns)
    uint64_t blocked_time;      ///< Cumulative time in BLOCKED state (ns)
    uint64_t susp_ready_time;   ///< Cumulative time in SUSP_READY state (ns)
    uint64_t susp_blocked_time; ///< Cumulative time in SUSP_BLOCKED state (ns)
    uint64_t exit_time;         ///< Cumulative time in EXIT state (ns, typically 0)
} t_time_metrics;

// ========== Process Control Block ==========

/**
 * @brief Process Control Block - Core process management structure
 *
 * Contains all information necessary for process management including
 * identification, state, scheduling data, memory management, and I/O context.
 *
 * This structure is the fundamental unit of process management and is
 * accessed by all three scheduler levels (LTS, STS, MTS).
 */
typedef struct
{
    // ========== Process Identification ==========
    uint32_t pid;          ///< Unique process identifier (starts at 0)
    uint32_t pc;           ///< Program Counter (starts at 0)
    t_process_state state; ///< Current process state

    // ========== Process Metrics ==========
    t_state_metrics ME; ///< State transition counters
    t_time_metrics MT;  ///< Cumulative state timing metrics

    // ========== Memory Management ==========
    uint32_t size;          ///< Process memory requirement (bytes)
    char *pseudocode_file;  ///< Path to process pseudocode file
    uint32_t table_page_id; ///< First-level page table ID (assigned by Memory)

    // ========== Scheduling Algorithm Support ==========
    uint32_t estimated_burst;        ///< Next burst time estimate (SJF/SRT)
    uint32_t last_real_burst;        ///< Actual duration of last CPU burst
    struct timespec state_init_time; ///< Timestamp of current state entry

    // ========== Medium-Term Scheduler Context ==========
    pthread_t suspension_timer;       ///< Suspension timer thread ID
    uint32_t suspension_timer_active; ///< Suspension timer active flag

    // ========== I/O Management Context ==========
    char *io_device;                 ///< I/O device name (when BLOCKED)
    uint32_t io_time;                ///< I/O operation duration/remaining time
    struct timespec block_init_time; ///< Timestamp when entered BLOCKED state

} t_pcb;

#endif // PROCESS_STRUCTURE_H_
