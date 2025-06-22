#ifndef MEMORIA_MESSAGE_DESERIALIZATION_H_
#define MEMORIA_MESSAGE_DESERIALIZATION_H_

// ========== System Includes ==========
#include <stdint.h>
#include <stdbool.h>

// ========== Utils Library ==========
#include "../../utils/src/utils/utils.h"

// ========== Memory Space Management Serialization ==========

/**
 * @brief Deserializes memory space allocation request
 *
 * Processes incoming memory allocation requests from the kernel's
 * Long-Term Scheduler during process admission control. Extracts
 * the requested memory size for availability verification.
 *
 * @param socket_connection Source socket from kernel LTS
 *
 * @return uint32_t Requested memory size in bytes, 0 on protocol error
 *
 * @note Critical for process admission control coordination
 * @note Validates message format and size parameters
 * @note Essential for LTS-Memory module communication protocol
 * @note Implements timeout handling for robust communication
 */
uint32_t deserialize_ask_for_space(int socket_connection);

/**
 * @brief Serializes memory space availability response
 *
 * Transmits memory allocation decision back to the kernel's
 * Long-Term Scheduler, indicating whether requested memory
 * space is available for process admission.
 *
 * @param answer           Memory availability decision (true if available)
 * @param socket_connection Target socket to kernel LTS
 *
 * @note Critical for process admission control feedback
 * @note Enables LTS to make informed admission decisions
 * @note Essential for memory-aware scheduling algorithms
 * @note Implements reliable delivery mechanisms
 */
void serialize_answer_space(bool answer, int socket_connection);

#endif /* MEMORIA_MESSAGE_DESERIALIZATION_H_ */