#ifndef KERNEL_CONFIG_H_
#define KERNEL_CONFIG_H_

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <commons/config.h>
#include <commons/log.h>

// =============================================================================
// ESTRUCTURA DE CONFIGURACIÓN DEL KERNEL
// =============================================================================

typedef struct
{
    char *IP_MEMORIA;
    char *PUERTO_MEMORIA;
    char *PUERTO_ESCUCHA_DISPATCH;
    char *PUERTO_ESCUCHA_INTERRUPT;
    char *PUERTO_ESCUCHA_IO;
    char *ALGORITMO_CORTO_PLAZO;
    char *ALGORITMO_INGRESO_A_READY;
    char *ALFA;
    char *ESTIMACION_INICIAL;
    char *TIEMPO_SUSPENSION;
    char *LOG_LEVEL;
} t_kernel_config;

// =============================================================================
// PROTOTIPOS DE FUNCIONES PÚBLICAS
// =============================================================================

t_kernel_config *cargar_configuracion_kernel(const char *path, t_log *logger);
void destruir_configuracion_kernel(t_kernel_config *config);

// =============================================================================
// PROTOTIPOS DE FUNCIONES AUXILIARES PRIVADAS
// =============================================================================

static bool _load_all_config_values(t_config *config_file, t_kernel_config *kernel_config, t_log *logger);
static bool _load_config_string(t_config *config_file, const char *key, char **field, t_log *logger);

#endif /* KERNEL_CONFIG_H_ */