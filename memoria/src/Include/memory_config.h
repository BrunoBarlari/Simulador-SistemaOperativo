#ifndef MEMORY_CONFIG_H_
#define MEMORY_CONFIG_H_

#include <stdio.h>
#include <stdlib.h>
#include <commons/config.h>
#include <commons/log.h>
#include <stdint.h>
#include <string.h>

// Estructura para almacenar la configuración de la Memoria
typedef struct
{
    char *PUERTO_ESCUCHA;
    char *TAM_MEMORIA;
    char *TAM_PAGINA;
    char *ENTRADAS_POR_TABLA;
    char *CANTIDAD_NIVELES;
    char *RETARDO_MEMORIA;
    char *PATH_SWAPFILE;
    char *RETARDO_SWAP;
    char *LOG_LEVEL;
    char *DUMP_PATH; 
    char* PATH_INSTRUCCIONES;
    char* RETARDO_SWAPP;
} t_memory_config;


t_memory_config *cargar_configuracion_memoria(const char *path, t_log *logger);
void destruir_configuracion_memoria(t_memory_config *config);

#endif /* MEMORY_CONFIG_H_ */