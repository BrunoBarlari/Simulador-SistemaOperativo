#ifndef KERNEL_MESSAGE_SERIALIZATION_H_
#define KERNEL_MESSAGE_SERIALIZATION_H_

// ========== System Includes ==========
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

// ========== Utils Library ==========
#include "../../utils/src/utils/utils.h"

// ========== Message Protocol Structures ==========

/**
 * @brief Binary message buffer for network serialization
 *
 * Encapsulates serialized data with size information for reliable
 * network transmission between kernel modules. Supports variable-length
 * payloads with proper memory management.
 */
typedef struct
{
    uint32_t stream_size; ///< Total size of serialized payload in bytes
    uint32_t offset;      ///< Current read/write position in stream
    void *stream;         ///< Binary payload data
} t_buffer;

/**
 * @brief Network message envelope structure
 *
 * Standard message format for all inter-module communications.
 * Combines operation code identification with variable payload data
 * for protocol consistency across the OS simulation.
 */
typedef struct
{
    uint32_t op_code; ///< Operation code identifying message type
    t_buffer *buffer; ///< Serialized message payload
} t_message;

/**
 * @brief Process information structure for network transmission
 *
 * Contains essential process data received from external modules,
 * particularly used for process creation and admission protocols.
 */
typedef struct
{
    uint32_t process_size; ///< Process memory requirement in bytes
    char *pseudocode;      ///< Process pseudocode file path
    uint32_t pid;          ///< Process identifier
} t_process_recv;

// ========== Memory Management Serialization ==========

/**
 * @brief Serializes memory space request to memory module
 *
 * Creates and transmits a memory availability query for process admission.
 * Critical for Long-Term Scheduler coordination with memory management.
 *
 * @param process_size    Memory requirement in bytes
 * @param op_code        Operation code for memory request
 * @param socket_conexion Target socket for memory module
 *
 * @return void* Serialization result context (implementation-specific)
 *
 * @note Blocks until memory module responds with availability status
 * @note Essential for process admission control in LTS
 * @note Implements timeout handling for robustness
 */
void *serialize_ask_for_space(uint32_t process_size, op_code_t op_code, int socket_conexion);

/**
 * @brief Deserializes memory space response from memory module
 *
 * Processes the memory module's response to space availability queries,
 * updating global memory state for scheduler decision-making.
 *
 * @param socket_conection Source socket from memory module
 *
 * @return bool true if memory space is available, false otherwise
 *
 * @note Updates global_memory_space_available flag
 * @note Critical for process admission decisions
 * @note Handles network errors and invalid responses
 */
bool deserialize_recv_ask_for_space(int socket_conection);

// ========== Process Dispatch Serialization ==========

/**
 * @brief Serializes process dispatch message to CPU module
 *
 * Transmits process context (PID and program counter) to an available
 * CPU core for execution. Central to Short-Term Scheduler operations.
 *
 * @param pid             Process identifier
 * @param pc              Program counter value
 * @param op_code         CPU dispatch operation code
 * @param socket_conexion Target CPU socket
 *
 * @return void* Dispatch result context (implementation-specific)
 *
 * @note Critical for process execution initiation
 * @note Maintains process state consistency during dispatch
 * @note Implements retry logic for CPU communication failures
 */
void *serialize_send_process(uint32_t pid, uint32_t pc, op_code_t op_code, int socket_conexion);

/**
 * @brief Deserializes incoming process information
 *
 * Processes external process creation requests, typically from
 * system initialization or dynamic process spawning.
 *
 * @param socket_conection Source socket for process data
 *
 * @return t_process_recv* Process information structure, NULL on error
 *
 * @note Allocates memory for pseudocode string - caller must free
 * @note Validates process parameters before returning
 * @note Critical for system initialization and dynamic process creation
 */
t_process_recv *deserialize_process_recv(int socket_conection);

// ========== I/O Operations Serialization ==========

/**
 * @brief Deserializes I/O device name from I/O module
 *
 * Extracts device identification from I/O operation notifications,
 * enabling proper process blocking and device management.
 *
 * @param socket_conection Source socket from I/O module
 *
 * @return char* Device name string, NULL on error
 *
 * @note Caller must free returned string
 * @note Critical for I/O-bound process management
 * @note Supports dynamic I/O device registration
 */
char *deserialize_send_IoName(int socket_conection);

/**
 * @brief Serializes I/O operation timing information
 *
 * Transmits timing parameters for I/O operations, enabling
 * accurate simulation of device latencies and blocking behavior.
 *
 * @param time            I/O operation duration in milliseconds
 * @param op_code         I/O operation type code
 * @param socket_conexion Target I/O module socket
 *
 * @return void* Serialization result context (implementation-specific)
 *
 * @note Essential for realistic I/O simulation timing
 * @note Coordinates with Medium-Term Scheduler for blocking processes
 * @note Supports various I/O device types and latencies
 */
void *serialize_io_time(uint32_t time, op_code_t op_code, int socket_conexion);

#endif /* KERNEL_MESSAGE_SERIALIZATION_H_ */