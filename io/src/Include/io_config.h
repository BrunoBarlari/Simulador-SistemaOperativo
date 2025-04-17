#ifndef IO_CONFIG_H_
#define IO_CONFIG_H_

#include <stdio.h>
#include <stdlib.h>
#include <commons/config.h>
#include <commons/log.h>
#include <string.h>

// Estructura para almacenar la configuración del módulo IO
typedef struct
{
    char *IP_KERNEL;
    char *PUERTO_KERNEL;
    char *LOG_LEVEL;
} t_io_config;

t_io_config *cargar_configuracion_io(const char *path, t_log *logger);
void destruir_configuracion_io(t_io_config *config);

#endif /* IO_CONFIG_H_ */