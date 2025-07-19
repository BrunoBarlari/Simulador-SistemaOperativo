#ifndef IO_SIGNAL_HANDLER_H_
#define IO_SIGNAL_HANDLER_H_

#include <commons/log.h>
#include <unistd.h>
#include <signal.h>
#include <stdbool.h>
#include <pthread.h>
#include <string.h>
#include <errno.h>

/**
 * @brief Configura los manejadores de señales para el módulo IO
 *
 * Configura el manejo robusto de señales para entornos multihilo:
 * - Bloquea señales SIGINT y SIGTERM en hilos secundarios
 * - Configura manejadores solo en el hilo principal
 * - Usa SA_RESTART para evitar interrupciones de syscalls
 *
 * @param logger Logger para registrar eventos de configuración
 * @return 0 en éxito, -1 en error
 */
int setup_io_signal_handlers(t_log *logger);

/**
 * @brief Espera indefinidamente hasta recibir una señal de salida
 *
 * Implementa un bucle robusto que verifica periódicamente
 * la bandera de terminación usando usleep() en lugar de pause()
 * para evitar problemas con señales en entornos multihilo.
 */
void wait_for_io_exit_signal(void);

/**
 * @brief Verifica si se ha solicitado la salida del módulo IO
 * @return true si se solicitó salida, false en caso contrario
 */
bool is_io_exit_requested(void);

#endif /* IO_SIGNAL_HANDLER_H_ */