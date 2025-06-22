#ifndef IO_COMMUNICATION_PROTOCOL_H
#define IO_COMMUNICATION_PROTOCOL_H

// ========== System Includes ==========
#include <stdbool.h>
#include <stddef.h>

// ========== Commons Library ==========
#include <commons/log.h>

// ========== Local I/O Includes ==========
#include "IoMessageSerialization.h"

// ========== I/O Communication Protocol Functions ==========

/**
 * @brief Transmits I/O device name to kernel for registration
 *
 * Sends device identification information to the kernel's I/O subsystem
 * for device registration and availability notification. Critical for
 * dynamic I/O device discovery and process I/O request routing.
 *
 * @param logger         Logger instance for protocol operations
 * @param socket_conexion Pointer to kernel communication socket
 * @param nombre_io      I/O device name identifier (e.g., "DISK", "KEYBOARD")
 *
 * @return bool true if device name transmitted successfully, false on protocol error
 *
 * @note Essential for I/O device registration with kernel
 * @note Enables kernel to route I/O requests to appropriate devices
 * @note Supports dynamic device hot-plugging and discovery
 * @note Critical for process I/O blocking and completion handling
 */
bool send_IoName(t_log *logger, int *socket_conexion, char *nombre_io);

#endif // IO_COMMUNICATION_PROTOCOL_H