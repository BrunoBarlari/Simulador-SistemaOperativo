#ifndef TLB_H
#define TLB_H

// ========== System Includes ==========
#include <stdint.h>
#include <stdbool.h>

// ========== Commons Library ==========
#include <commons/log.h>

// ========== TLB Algorithm Definitions ==========

/**
 * @brief TLB replacement algorithm enumeration
 *
 * Defines available replacement algorithms for Translation Lookaside Buffer
 * management. Each algorithm optimizes for different access patterns and
 * performance characteristics.
 */
typedef enum
{
    FIFO, ///< First-In-First-Out replacement policy
    LRU   ///< Least Recently Used replacement policy
} tlb_algoritmo_t;

// ========== TLB Entry Structure ==========

/**
 * @brief Translation Lookaside Buffer entry
 *
 * Represents a single TLB entry containing virtual-to-physical address
 * translation information with metadata for replacement algorithm support.
 * Critical for efficient virtual memory address translation.
 */
typedef struct
{
    // ========== Address Translation ==========
    int pid;         ///< Process identifier owning this translation
    uint32_t pagina; ///< Virtual page number
    int marco;       ///< Physical frame number

    // ========== Replacement Algorithm Support ==========
    uint64_t last_used;   ///< Timestamp for LRU algorithm
    uint64_t insert_time; ///< Insertion timestamp for FIFO algorithm

    // ========== Entry State ==========
    bool valido; ///< Entry validity flag
} entrada_tlb;

// ========== TLB Management Functions ==========

/**
 * @brief Initializes Translation Lookaside Buffer
 *
 * Sets up TLB with specified capacity and replacement algorithm.
 * Must be called during CPU core initialization before any
 * virtual memory operations.
 *
 * @param max_entries Maximum number of TLB entries
 * @param alg        Replacement algorithm (FIFO/LRU)
 *
 * @note Allocates internal TLB data structures
 * @note Configures replacement algorithm parameters
 * @note Essential for virtual memory translation performance
 */
void tlb_init(int max_entries, tlb_algoritmo_t alg);

/**
 * @brief Searches for virtual address translation in TLB
 *
 * Performs TLB lookup for virtual-to-physical address translation.
 * Updates access metadata for LRU algorithm. Critical for
 * memory access performance optimization.
 *
 * @param pid    Process identifier
 * @param pagina Virtual page number to translate
 * @param logger Logger instance for TLB operations
 *
 * @return int Physical frame number on TLB hit, -1 on TLB miss
 *
 * @note Updates LRU metadata on successful lookup
 * @note Logs TLB hit/miss statistics for performance analysis
 * @note Critical path function for memory access performance
 */
int tlb_buscar(int pid, uint32_t pagina, t_log *logger);

/**
 * @brief Adds new translation entry to TLB
 *
 * Inserts virtual-to-physical address translation into TLB.
 * Implements replacement algorithm when TLB is at capacity.
 * Essential for caching frequently accessed translations.
 *
 * @param pid    Process identifier
 * @param pagina Virtual page number
 * @param marco  Physical frame number
 *
 * @note Implements configured replacement algorithm (FIFO/LRU)
 * @note Updates access timestamps for algorithm support
 * @note Critical for TLB miss handling and performance
 */
void tlb_agregar(int pid, uint32_t pagina, int marco);

/**
 * @brief Invalidates all TLB entries for a specific process
 *
 * Removes all address translations for a process during
 * process termination or context switch. Prevents stale
 * translation usage across process boundaries.
 *
 * @param pid Process identifier to invalidate
 *
 * @note Called during process cleanup and termination
 * @note Prevents address space contamination
 * @note Essential for process isolation and security
 */
void tlb_limpiar_pid(int pid);

/**
 * @brief Invalidates entire TLB contents
 *
 * Clears all TLB entries, typically used during system
 * reset or major memory management operations.
 *
 * @note Flushes all cached address translations
 * @note Used during system state changes
 * @note Impacts performance until TLB repopulates
 */
void tlb_limpiar_todo(void);

#endif