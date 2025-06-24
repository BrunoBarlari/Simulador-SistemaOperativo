#include "Include/io_config.h"

t_io_config *cargar_configuracion_io(const char *path, t_log *logger)
{
    t_config *config_file = config_create((char *)path);
    if (config_file == NULL)
    {
        log_error(logger, "No se pudo abrir el archivo de configuración en: %s", path);
        return NULL;
    }

    t_io_config *io_config = malloc(sizeof(t_io_config));
    if (io_config == NULL)
    {
        log_error(logger, "Error al alocar memoria para la configuración de IO");
        config_destroy(config_file);
        return NULL;
    }

// Macro para cargar valores de configuración como strings
#define LOAD_CONFIG_STRING(key, field)                                                  \
    {                                                                                   \
        if (!config_has_property(config_file, key))                                     \
        {                                                                               \
            log_error(logger, "Falta la clave %s en el archivo de configuración", key); \
            destruir_configuracion_io(io_config);                                       \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
        char *temp_##field = config_get_string_value(config_file, key);                 \
        if (temp_##field == NULL)                                                       \
        {                                                                               \
            log_error(logger, "Error al leer el valor de %s", key);                     \
            destruir_configuracion_io(io_config);                                       \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
        io_config->field = strdup(temp_##field);                                        \
        if (io_config->field == NULL)                                                   \
        {                                                                               \
            log_error(logger, "Error al duplicar el string para %s", key);              \
            destruir_configuracion_io(io_config);                                       \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
    }

    // Cargar todos los valores del archivo como strings
    LOAD_CONFIG_STRING("IP_KERNEL", IP_KERNEL);
    LOAD_CONFIG_STRING("PUERTO_KERNEL", PUERTO_KERNEL);
    LOAD_CONFIG_STRING("LOG_LEVEL", LOG_LEVEL);

#undef LOAD_CONFIG_STRING

    log_debug(logger, "Archivo de configuración cargado correctamente.");

    // Destruir el objeto t_config ya que hemos duplicado los strings necesarios
    config_destroy(config_file);

    return io_config;
}

void destruir_configuracion_io(t_io_config *config)
{
    if (config != NULL)
    {
        // Liberar los strings que fueron duplicados con strdup
        free(config->IP_KERNEL);
        free(config->PUERTO_KERNEL);
        free(config->LOG_LEVEL);

        // Liberar la estructura principal
        free(config);
    }
}