#ifndef KERNElCOMMUNICATIONPROTOCOL_H_
#define KERNElCOMMUNICATIONPROTOCOL_H_

#include <commons/log.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>

/**
 * @brief Configura los manejadores para las señales de terminación (SIGINT, SIGTERM).
 * * @param logger Puntero al logger principal para registrar errores durante la configuración.
 * @return int 0 si la configuración fue exitosa, -1 si hubo un error.
 */
int setup_signal_handlers(t_log *logger);

/**
 * @brief Pone al hilo llamador a dormir hasta que se reciba una señal de terminación
 * configurada por setup_signal_handlers.
 */
void wait_for_exit_signal(void);

#endif