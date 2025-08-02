#include "Include/memory_config.h"

t_memory_config *cargar_configuracion_memoria(const char *path, t_log *logger)
{
    t_config *config_file = config_create((char *)path);
    if (config_file == NULL)
    {
        log_error(logger, "No se pudo abrir el archivo de configuración en: %s", path);
        return NULL;
    }

    t_memory_config *memory_config = malloc(sizeof(t_memory_config));
    if (memory_config == NULL)
    {
        log_error(logger, "Error al alocar memoria para la configuración de Memoria");
        config_destroy(config_file);
        return NULL;
    }

// Macro para cargar valores de configuración como strings
#define LOAD_CONFIG_STRING(key, field)                                                  \
    {                                                                                   \
        if (!config_has_property(config_file, key))                                     \
        {                                                                               \
            log_error(logger, "Falta la clave %s en el archivo de configuración", key); \
            destruir_configuracion_memoria(memory_config);                              \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
        char *temp_##field = config_get_string_value(config_file, key);                 \
        if (temp_##field == NULL)                                                       \
        {                                                                               \
            log_error(logger, "Error al leer el valor de %s", key);                     \
            destruir_configuracion_memoria(memory_config);                              \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
        memory_config->field = strdup(temp_##field);                                    \
        if (memory_config->field == NULL)                                               \
        {                                                                               \
            log_error(logger, "Error al duplicar el string para %s", key);              \
            destruir_configuracion_memoria(memory_config);                              \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
    }

    // Cargar todos los valores del archivo como strings
    LOAD_CONFIG_STRING("PUERTO_ESCUCHA", PUERTO_ESCUCHA);
    LOAD_CONFIG_STRING("TAM_MEMORIA", TAM_MEMORIA);
    LOAD_CONFIG_STRING("TAM_PAGINA", TAM_PAGINA);
    LOAD_CONFIG_STRING("ENTRADAS_POR_TABLA", ENTRADAS_POR_TABLA);
    LOAD_CONFIG_STRING("CANTIDAD_NIVELES", CANTIDAD_NIVELES);
    LOAD_CONFIG_STRING("RETARDO_MEMORIA", RETARDO_MEMORIA);
    LOAD_CONFIG_STRING("PATH_SWAPFILE", PATH_SWAPFILE);
    LOAD_CONFIG_STRING("RETARDO_SWAP", RETARDO_SWAP);
    LOAD_CONFIG_STRING("LOG_LEVEL", LOG_LEVEL);
    LOAD_CONFIG_STRING("DUMP_PATH", DUMP_PATH);
    LOAD_CONFIG_STRING("PATH_INSTRUCCIONES", PATH_INSTRUCCIONES);
    LOAD_CONFIG_STRING("RETARDO_SWAPP", RETARDO_SWAPP);

#undef LOAD_CONFIG_STRING

    log_debug(logger, "Archivo de configuración cargado correctamente.");

    // Destruir el objeto t_config ya que hemos duplicado los strings necesarios
    config_destroy(config_file);

    return memory_config;
}

void destruir_configuracion_memoria(t_memory_config *config)
{
    if (config != NULL)
    {
        // Liberar los strings que fueron duplicados con strdup
        free(config->PUERTO_ESCUCHA);
        free(config->TAM_MEMORIA);
        free(config->TAM_PAGINA);
        free(config->ENTRADAS_POR_TABLA);
        free(config->CANTIDAD_NIVELES);
        free(config->RETARDO_MEMORIA);
        free(config->PATH_SWAPFILE);
        free(config->RETARDO_SWAP);
        free(config->LOG_LEVEL);
        free(config->DUMP_PATH);
        free(config->PATH_INSTRUCCIONES);
        free(config->RETARDO_SWAPP);

        // Liberar la estructura principal
        free(config);
    }
}