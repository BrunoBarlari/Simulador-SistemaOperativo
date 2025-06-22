#ifndef IO_CONNECTIONS_LIST_H_
#define IO_CONNECTIONS_LIST_H_

// ========== System Includes ==========
#include <stdio.h>
#include <unistd.h>
#include <signal.h>
#include <stdbool.h>

// ========== Commons Library ==========
#include <commons/log.h>
#include <commons/collections/list.h>

// ========== Utils Library ==========
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum

// ========== Local Kernel Includes ==========
#include "Include/process_structure.h"

// ========== I/O Device Management Structures ==========

/**
 * @brief I/O device connection descriptor
 *
 * Represents a connected I/O device with its associated process queues.
 * Manages device-specific process blocking and completion handling.
 * Essential for realistic I/O simulation and process state management.
 */
typedef struct
{
    // ========== Device Identification ==========
    char *nombre; ///< Device name identifier (e.g., "DISK", "KEYBOARD")
    int socket;   ///< Socket file descriptor for device communication

    // ========== Process Queue Management ==========
    t_list *processes_waiting_io; ///< Queue of processes waiting for this device
    t_pcb *process_in_charge;     ///< Currently serviced process (NULL if idle)

} IOs_conectados_t;

// ========== I/O Device Management Functions ==========

/**
 * @brief Initializes the global I/O devices list
 *
 * Sets up the data structure for tracking all connected I/O devices.
 * Must be called during kernel initialization before any I/O operations.
 *
 * @note Creates thread-safe list structure for concurrent access
 * @note Initializes device-specific process queues
 * @note Essential prerequisite for I/O-bound process management
 */
void init_ios_connected_list();

/**
 * @brief Adds a process to an I/O device's waiting queue
 *
 * Enqueues a process for I/O service on the specified device.
 * Critical for managing I/O-bound processes and device scheduling.
 *
 * @param io_nombre Device name to queue process for
 * @param pcb       Process Control Block to enqueue
 *
 * @return bool true if successfully enqueued, false if device not found
 *
 * @note Thread-safe operation with proper queue synchronization
 * @note Updates process state to BLOCKED automatically
 * @note Triggers Medium-Term Scheduler for potential suspension
 */
bool add_pcb_to_io_wait_queue(char *io_nombre, t_pcb *pcb);

/**
 * @brief Checks if an I/O device is currently connected
 *
 * Validates device availability before attempting I/O operations.
 * Prevents process blocking on non-existent devices.
 *
 * @param nombre Device name to check
 *
 * @return bool true if device is connected and available, false otherwise
 *
 * @note Used for I/O request validation
 * @note Supports dynamic device detection and management
 */
bool is_io_device_connected(char *nombre);

/**
 * @brief Checks if an I/O device has processes waiting
 *
 * Determines if there are processes queued for service on the device.
 * Used for scheduling decisions and device utilization optimization.
 *
 * @param io_nombre Device name to check
 *
 * @return bool true if processes are waiting, false if queue is empty
 *
 * @note Critical for I/O scheduling algorithms
 * @note Enables efficient device resource allocation
 */
bool io_has_waiting_processes(char *io_nombre);

/**
 * @brief Registers a new I/O device connection
 *
 * Adds a newly connected I/O device to the global device registry.
 * Enables dynamic device discovery and hot-plugging simulation.
 *
 * @param nombre Device name identifier
 * @param socket Device communication socket file descriptor
 *
 * @note Creates device-specific process queue
 * @note Enables immediate I/O request processing
 * @note Supports runtime device configuration changes
 */
void add_io_device(char *nombre, int socket);

#endif /* IO_CONNECTIONS_LIST_H_ */