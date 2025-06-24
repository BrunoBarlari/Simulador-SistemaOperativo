#include "Include/cpu_config.h"

t_cpu_config *cargar_configuracion_cpu(const char *path, t_log *logger)
{
    t_config *config_file = config_create((char *)path);
    if (config_file == NULL)
    {
        log_error(logger, "No se pudo abrir el archivo de configuración en: %s", path);
        return NULL;
    }

    t_cpu_config *cpu_config = malloc(sizeof(t_cpu_config));
    if (cpu_config == NULL)
    {
        log_error(logger, "Error al alocar memoria para la configuración de CPU");
        config_destroy(config_file);
        return NULL;
    }

// Macro para cargar valores de configuración como strings
#define LOAD_CONFIG_STRING(key, field)                                                  \
    {                                                                                   \
        if (!config_has_property(config_file, key))                                     \
        {                                                                               \
            log_error(logger, "Falta la clave %s en el archivo de configuración", key); \
            destruir_configuracion_cpu(cpu_config);                                     \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
        char *temp_##field = config_get_string_value(config_file, key);                 \
        if (temp_##field == NULL)                                                       \
        {                                                                               \
            log_error(logger, "Error al leer el valor de %s", key);                     \
            destruir_configuracion_cpu(cpu_config);                                     \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
        cpu_config->field = strdup(temp_##field);                                       \
        if (cpu_config->field == NULL)                                                  \
        {                                                                               \
            log_error(logger, "Error al duplicar el string para %s", key);              \
            destruir_configuracion_cpu(cpu_config);                                     \
            config_destroy(config_file);                                                \
            return NULL;                                                                \
        }                                                                               \
    }

    // Cargar todos los valores del archivo como strings
    LOAD_CONFIG_STRING("IP_MEMORIA", IP_MEMORIA);
    LOAD_CONFIG_STRING("PUERTO_MEMORIA", PUERTO_MEMORIA);
    LOAD_CONFIG_STRING("IP_KERNEL", IP_KERNEL);
    LOAD_CONFIG_STRING("PUERTO_KERNEL_DISPATCH", PUERTO_KERNEL_DISPATCH);
    LOAD_CONFIG_STRING("PUERTO_KERNEL_INTERRUPT", PUERTO_KERNEL_INTERRUPT);
    LOAD_CONFIG_STRING("ENTRADAS_TLB", ENTRADAS_TLB);
    LOAD_CONFIG_STRING("REEMPLAZO_TLB", REEMPLAZO_TLB);
    LOAD_CONFIG_STRING("ENTRADAS_CACHE", ENTRADAS_CACHE);
    LOAD_CONFIG_STRING("REEMPLAZO_CACHE", REEMPLAZO_CACHE);
    LOAD_CONFIG_STRING("RETARDO_CACHE", RETARDO_CACHE);
    LOAD_CONFIG_STRING("LOG_LEVEL", LOG_LEVEL);

#undef LOAD_CONFIG_STRING

    log_debug(logger, "Archivo de configuración cargado correctamente.");

    // Destruir el objeto t_config ya que hemos duplicado los strings necesarios
    config_destroy(config_file);

    return cpu_config;
}

void destruir_configuracion_cpu(t_cpu_config *config)
{
    if (config != NULL)
    {
        // Liberar los strings que fueron duplicados con strdup
        free(config->IP_MEMORIA);
        free(config->PUERTO_MEMORIA);
        free(config->IP_KERNEL);
        free(config->PUERTO_KERNEL_DISPATCH);
        free(config->PUERTO_KERNEL_INTERRUPT);
        free(config->ENTRADAS_TLB);
        free(config->REEMPLAZO_TLB);
        free(config->ENTRADAS_CACHE);
        free(config->REEMPLAZO_CACHE);
        free(config->RETARDO_CACHE);
        free(config->LOG_LEVEL);

        // Liberar la estructura principal
        free(config);
    }
}