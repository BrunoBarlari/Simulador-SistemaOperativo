#ifndef KERNEL_CONFIG_H_
#define KERNEL_CONFIG_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <commons/config.h>
#include <commons/log.h>
#include <string.h>

// Estructura para almacenar la configuración del Kernel
typedef struct
{
    char *IP_MEMORIA;
    char *PUERTO_MEMORIA;
    char *PUERTO_ESCUCHA_DISPATCH;
    char *PUERTO_ESCUCHA_INTERRUPT;
    char *PUERTO_ESCUCHA_IO;
    char *ALGORITMO_PLANIFICACION;
    char *ALGORITMO_COLA_NEW;
    char *ALFA;
    char *TIEMPO_SUSPENSION;
    char *LOG_LEVEL;
} t_kernel_config;

t_kernel_config *cargar_configuracion_kernel(const char *path, t_log *logger);
void destruir_configuracion_kernel(t_kernel_config *config);

#endif /* KERNEL_CONFIG_H_ */