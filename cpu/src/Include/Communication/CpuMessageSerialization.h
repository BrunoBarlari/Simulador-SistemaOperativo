#ifndef CPU_MESSAGE_SERIALIZATION_H
#define CPU_MESSAGE_SERIALIZATION_H

// ========== Local CPU Includes ==========
#include "Include/cpu_main.h"

// ========== Process Context Serialization ==========

/**
 * @brief Deserializes incoming process execution context
 *
 * Extracts process information (PID, PC) from kernel dispatch messages
 * and populates the CPU's process execution context. Critical for
 * receiving process execution requests from the Short-Term Scheduler.
 *
 * @param process_context CPU process execution context to populate
 *
 * @return int 0 on successful deserialization, -1 on protocol error
 *
 * @note Updates process_context with PID and program counter
 * @note Validates message format and process parameters
 * @note Essential for process dispatch from kernel to CPU core
 * @note Implements protocol version compatibility checking
 */
int deserialize_process(struct t_cycle_process *process_context);

// ========== Memory Communication Serialization ==========

/**
 * @brief Serializes instruction fetch request to memory module
 *
 * Creates and transmits memory access requests for instruction fetching
 * during the CPU execution cycle. Handles virtual address translation
 * requests and TLB miss processing.
 *
 * @param process_context Current process execution context
 *
 * @return int 0 on successful transmission, -1 on communication error
 *
 * @note Critical for instruction fetch operations
 * @note Supports virtual memory address translation
 * @note Implements TLB lookup and miss handling protocols
 * @note Essential for realistic memory hierarchy simulation
 */
int serialize_send_inst_request(struct t_cycle_process *process_context);

/**
 * @brief Deserializes instruction data from memory module
 *
 * Processes memory module responses containing instruction data,
 * handling cache hits/misses and memory access latencies.
 * Updates CPU execution context with fetched instruction.
 *
 * @param process_context Process execution context to update
 *
 * @return int 0 on successful instruction receipt, -1 on memory error
 *
 * @note Updates process execution state with fetched instruction
 * @note Handles memory access timing simulation
 * @note Supports cache coherency and memory hierarchy operations
 * @note Critical for CPU instruction execution pipeline
 */
int deserialize_mem_instruction(struct t_cycle_process *process_context);

// ========== Process Initialization Serialization ==========

/**
 * @brief Serializes process initialization request to memory module
 *
 * Transmits process creation parameters to memory management for
 * virtual memory space allocation and page table initialization.
 * Essential for process admission and memory allocation coordination.
 *
 * @param socket_memoria Memory module communication socket
 * @param path          Process pseudocode file path
 * @param size          Process memory requirement in bytes
 * @param logger        Logger instance for initialization tracking
 *
 * @return int 0 on successful initialization request, -1 on failure
 *
 * @note Coordinates with memory module for process space allocation
 * @note Establishes virtual memory mapping for new processes
 * @note Critical for process creation and admission control
 * @note Supports dynamic process loading and memory management
 */
int serialize_init_proc(int socket_memoria, char *path, int size, t_log *logger);

#endif // CPU_MESSAGE_SERIALIZATION_H
