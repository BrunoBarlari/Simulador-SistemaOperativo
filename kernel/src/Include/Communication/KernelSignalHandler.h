#ifndef KERNEL_SIGNAL_HANDLER_H_
#define KERNEL_SIGNAL_HANDLER_H_

#include <commons/log.h>
#include <unistd.h>
#include <signal.h>
#include <stdbool.h>

/**
 * @brief Configura los manejadores de señales del sistema
 * @param logger Logger para registrar eventos de configuración
 * @return 0 en éxito, -1 en error
 */
int setup_signal_handlers(t_log *logger);

/**
 * @brief Espera indefinidamente hasta recibir una señal de salida
 */
void wait_for_exit_signal(void);

/**
 * @brief Verifica si se ha solicitado la salida del sistema
 * @return true si se solicitó salida, false en caso contrario
 */
bool is_exit_requested(void);

#endif /* KERNEL_SIGNAL_HANDLER_H_ */