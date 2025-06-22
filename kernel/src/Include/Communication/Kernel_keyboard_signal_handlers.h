#ifndef KERNEL_KEYBOARD_SIGNAL_HANDLERS_H_
#define KERNEL_KEYBOARD_SIGNAL_HANDLERS_H_

// ========== System Includes ==========
#include <signal.h>
#include <unistd.h>
#include <stdio.h>

// ========== Commons Library ==========
#include <commons/log.h>

// ========== Signal Management Functions ==========

/**
 * @brief Configures keyboard and system signal handlers
 *
 * Establishes signal handlers for graceful kernel shutdown and
 * scheduler control. Handles SIGINT (Ctrl+C), SIGTERM, and custom
 * signals for coordinating system lifecycle events.
 *
 * Signal Handlers Configured:
 * - SIGINT: Graceful shutdown with resource cleanup
 * - SIGTERM: System termination with scheduler coordination
 * - Custom signals: Scheduler activation and control
 *
 * @param logger Logger instance for signal event tracking
 *
 * @return int 0 on successful configuration, -1 on setup failure
 *
 * @note Critical for preventing resource leaks during shutdown
 * @note Enables coordinated shutdown across all scheduler threads
 * @note Integrates with process cleanup and memory deallocation
 */
int setup_signal_handlers(t_log *logger);

/**
 * @brief Blocks until system exit signal is received
 *
 * Provides a synchronization point for the main kernel thread,
 * blocking execution until a termination signal is received.
 * Essential for maintaining kernel lifecycle coordination.
 *
 * @note Typically called from main kernel execution loop
 * @note Works in conjunction with signal handlers for clean shutdown
 * @note Enables graceful termination of all system components
 */
void wait_for_exit_signal(void);

#endif /* KERNEL_KEYBOARD_SIGNAL_HANDLERS_H_ */