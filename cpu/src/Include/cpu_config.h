#ifndef CPU_CONFIG_H_
#define CPU_CONFIG_H_

// Standard C libraries
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

// Commons libraries
#include <commons/config.h>
#include <commons/log.h>

// Estructura para almacenar la configuración de la CPU
typedef struct
{
    char *IP_MEMORIA;
    char *PUERTO_MEMORIA;
    char *IP_KERNEL;
    char *PUERTO_KERNEL_DISPATCH;
    char *PUERTO_KERNEL_INTERRUPT;
    char *ENTRADAS_TLB;
    char *REEMPLAZO_TLB;
    char *ENTRADAS_CACHE;
    char *REEMPLAZO_CACHE;
    char *RETARDO_CACHE;
    char *LOG_LEVEL;
} t_cpu_config;



t_cpu_config *cargar_configuracion_cpu(const char *path, t_log *logger);
void destruir_configuracion_cpu(t_cpu_config *config);

#endif /* CPU_CONFIG_H_ */
