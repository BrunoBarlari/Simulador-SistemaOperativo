#ifndef IO_MESSAGE_SERIALIZATION_H
#define IO_MESSAGE_SERIALIZATION_H

// ========== System Includes ==========
#include <stdint.h>
#include <stdlib.h>

// ========== Commons Library ==========
#include <commons/log.h>

// ========== Utils Library ==========
#include "../../../utils/src/utils/utils.h" // Fixed include path for the shared op_code_t enum

// ========== Message Buffer Structures ==========

/**
 * @brief Binary message buffer for I/O communication serialization
 *
 * Encapsulates serialized data with size information for reliable
 * network transmission between I/O devices and kernel modules.
 * Supports variable-length payloads with proper memory management.
 */
typedef struct
{
    uint32_t stream_size; ///< Total size of serialized payload in bytes
    uint32_t offset;      ///< Current read/write position in stream
    void *stream;         ///< Binary payload data
} t_buffer;

/**
 * @brief I/O module message envelope structure
 *
 * Standard message format for all I/O device communications with kernel.
 * Combines operation code identification with variable payload data
 * for protocol consistency across I/O device operations.
 */
typedef struct
{
    op_code_t op_code; ///< Operation code identifying message type
    t_buffer *buffer;  ///< Serialized message payload
} t_IoMessage;

// ========== I/O Device Registration Serialization ==========

/**
 * @brief Serializes I/O device name for kernel registration
 *
 * Creates and transmits device identification message to kernel's
 * I/O subsystem for device registration and discovery. Essential
 * for dynamic I/O device management and process I/O routing.
 *
 * @param logger         Logger instance for serialization operations
 * @param nombre_io      I/O device name identifier
 * @param op_code        Operation code for device registration
 * @param socket_conexion Target kernel socket for registration
 *
 * @return void* Serialization result context (implementation-specific)
 *
 * @note Critical for I/O device registration with kernel
 * @note Enables kernel to route I/O requests to appropriate devices
 * @note Supports hot-plugging and dynamic device discovery
 * @note Essential for process I/O blocking and completion coordination
 */
void *serialize_send_IoName(t_log *logger, char *nombre_io, op_code_t op_code, int socket_conexion);

// ========== Buffer Management Functions ==========

/**
 * @brief Creates new message buffer with specified capacity
 *
 * Allocates and initializes a message buffer for serialization operations.
 * Provides foundation for variable-length message construction.
 *
 * @param size Buffer capacity in bytes
 *
 * @return t_buffer* Allocated buffer structure, NULL on allocation failure
 *
 * @note Caller must free buffer using buffer_destroy()
 * @note Initializes offset to 0 for sequential writing
 * @note Essential for message construction and serialization
 */
t_buffer *buffer_create(uint32_t size);

/**
 * @brief Safely destroys message buffer and frees resources
 *
 * Performs cleanup of buffer memory and structure to prevent
 * memory leaks during message processing operations.
 *
 * @param buffer Buffer structure to destroy
 *
 * @note Handles NULL pointers gracefully
 * @note Frees both buffer structure and payload memory
 * @note Should be called for all created buffers
 */
void buffer_destroy(t_buffer *buffer);

/**
 * @brief Adds string data to message buffer
 *
 * Serializes string data into buffer with length prefix for
 * reliable string transmission and deserialization.
 *
 * @param buffer Buffer to write string data
 * @param length String length in bytes
 * @param string String data to serialize
 *
 * @note Includes length prefix for safe deserialization
 * @note Updates buffer offset for sequential operations
 * @note Handles string encoding and null termination
 */
void buffer_add_string(t_buffer *buffer, uint32_t length, char *string);

/**
 * @brief Reads string data from message buffer
 *
 * Deserializes string data from buffer, extracting length
 * prefix and string content for message processing.
 *
 * @param buffer Buffer containing serialized string
 * @param length Output parameter for string length
 *
 * @return char* Deserialized string, NULL on read error
 *
 * @note Caller must free returned string
 * @note Updates buffer offset for sequential reading
 * @note Validates buffer bounds to prevent overruns
 */
char *buffer_read_string(t_buffer *buffer, uint32_t *length);

#endif // IO_MESSAGE_SERIALIZATION_H