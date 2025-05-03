#include "Include/kernel_config.h"

t_kernel_config *cargar_configuracion_kernel(const char *path, t_log *logger)
{
    t_config *config_file = config_create((char *)path);
    if (config_file == NULL)
    {
        log_error(logger, "No se pudo abrir el archivo de configuración en: %s", path);
        return NULL;
    }

    t_kernel_config *kernel_config = malloc(sizeof(t_kernel_config));
    if (kernel_config == NULL)
    {
        log_error(logger, "Error al alocar memoria para la configuración de Kernel");
        config_destroy(config_file);
        return NULL;
    }

// Macro para cargar valores de configuración como strings
#define LOAD_CONFIG_STRING(key, field)                                                  \
    {                                                                                   \
        if (!config_has_property(config_file, key))                                     \
        {                                                                               \
            log_error(logger, "Falta la clave %s en el archivo de configuración", key); \
            destruir_configuracion_kernel(kernel_config);                               \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
        char *temp_##field = config_get_string_value(config_file, key);                 \
        if (temp_##field == NULL)                                                       \
        {                                                                               \
            log_error(logger, "Error al leer el valor de %s", key);                     \
            destruir_configuracion_kernel(kernel_config);                               \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
        kernel_config->field = strdup(temp_##field);                                    \
        if (kernel_config->field == NULL)                                               \
        {                                                                               \
            log_error(logger, "Error al duplicar el string para %s", key);              \
            destruir_configuracion_kernel(kernel_config);                               \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
    }

    // Cargar todos los valores del archivo como strings
    LOAD_CONFIG_STRING("IP_MEMORIA", IP_MEMORIA);
    LOAD_CONFIG_STRING("PUERTO_MEMORIA", PUERTO_MEMORIA);
    LOAD_CONFIG_STRING("PUERTO_ESCUCHA_DISPATCH", PUERTO_ESCUCHA_DISPATCH);
    LOAD_CONFIG_STRING("PUERTO_ESCUCHA_INTERRUPT", PUERTO_ESCUCHA_INTERRUPT);
    LOAD_CONFIG_STRING("PUERTO_ESCUCHA_IO", PUERTO_ESCUCHA_IO);
    LOAD_CONFIG_STRING("ALGORITMO_CORTO_PLAZO", ALGORITMO_CORTO_PLAZO);
    LOAD_CONFIG_STRING("ALGORITMO_INGRESO_A_READY", ALGORITMO_INGRESO_A_READY);
    LOAD_CONFIG_STRING("ALFA", ALFA);
    LOAD_CONFIG_STRING("ESTIMACION_INICIAL", ESTIMACION_INICIAL);  
    LOAD_CONFIG_STRING("TIEMPO_SUSPENSION", TIEMPO_SUSPENSION);
    LOAD_CONFIG_STRING("LOG_LEVEL", LOG_LEVEL);

#undef LOAD_CONFIG_STRING

    log_info(logger, "Archivo de configuración del Kernel cargado correctamente.");

    // Destruir el objeto t_config ya que hemos duplicado los strings necesarios
    config_destroy(config_file);

    return kernel_config;
}

void destruir_configuracion_kernel(t_kernel_config *config)
{
    if (config != NULL)
    {
        // Liberar los strings que fueron duplicados con strdup
        free(config->IP_MEMORIA);
        free(config->PUERTO_MEMORIA);
        free(config->PUERTO_ESCUCHA_DISPATCH);
        free(config->PUERTO_ESCUCHA_INTERRUPT);
        free(config->PUERTO_ESCUCHA_IO);
        free(config->ALGORITMO_CORTO_PLAZO);
        free(config->ALGORITMO_INGRESO_A_READY);
        free(config->ALFA);
        free(config->ESTIMACION_INICIAL);
        free(config->TIEMPO_SUSPENSION);
        free(config->LOG_LEVEL);

        // Liberar la estructura principal
        free(config);
    }
}