#include "Include/kernel_config.h"

// =============================================================================
// CONFIGURACIÓN DEL KERNEL
// =============================================================================

t_kernel_config *cargar_configuracion_kernel(const char *path, t_log *logger)
{
    if (!path || !logger)
    {
        log_error(logger, "Parámetros inválidos para cargar configuración");
        return NULL;
    }

    t_config *config_file = config_create((char *)path);
    if (!config_file)
    {
        log_error(logger, "No se pudo abrir el archivo de configuración en: %s", path);
        return NULL;
    }

    t_kernel_config *kernel_config = malloc(sizeof(t_kernel_config));
    if (!kernel_config)
    {
        log_error(logger, "Error al alocar memoria para la configuración de Kernel");
        config_destroy(config_file);
        return NULL;
    }

    // Inicializar todos los punteros a NULL para evitar problemas en cleanup
    memset(kernel_config, 0, sizeof(t_kernel_config));

    // Cargar configuración usando función auxiliar
    if (!_load_all_config_values(config_file, kernel_config, logger))
    {
        destruir_configuracion_kernel(kernel_config);
        config_destroy(config_file);
        return NULL;
    }

    config_destroy(config_file);
    log_debug(logger, "Archivo de configuración del Kernel cargado correctamente.");

    return kernel_config;
}

void destruir_configuracion_kernel(t_kernel_config *config)
{
    if (!config)
        return;

    // Liberar todos los strings que fueron duplicados con strdup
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

    free(config);
}

// =============================================================================
// FUNCIONES AUXILIARES PRIVADAS
// =============================================================================

static bool _load_all_config_values(t_config *config_file, t_kernel_config *kernel_config, t_log *logger)
{
    // Definir todas las claves de configuración
    struct config_mapping
    {
        const char *key;
        char **field;
    } config_mappings[] = {
        {"IP_MEMORIA", &kernel_config->IP_MEMORIA},
        {"PUERTO_MEMORIA", &kernel_config->PUERTO_MEMORIA},
        {"PUERTO_ESCUCHA_DISPATCH", &kernel_config->PUERTO_ESCUCHA_DISPATCH},
        {"PUERTO_ESCUCHA_INTERRUPT", &kernel_config->PUERTO_ESCUCHA_INTERRUPT},
        {"PUERTO_ESCUCHA_IO", &kernel_config->PUERTO_ESCUCHA_IO},
        {"ALGORITMO_CORTO_PLAZO", &kernel_config->ALGORITMO_CORTO_PLAZO},
        {"ALGORITMO_INGRESO_A_READY", &kernel_config->ALGORITMO_INGRESO_A_READY},
        {"ALFA", &kernel_config->ALFA},
        {"ESTIMACION_INICIAL", &kernel_config->ESTIMACION_INICIAL},
        {"TIEMPO_SUSPENSION", &kernel_config->TIEMPO_SUSPENSION},
        {"LOG_LEVEL", &kernel_config->LOG_LEVEL},
        {NULL, NULL} // Terminador
    };

    // Cargar cada valor de configuración
    for (int i = 0; config_mappings[i].key != NULL; i++)
    {
        if (!_load_config_string(config_file, config_mappings[i].key,
                                 config_mappings[i].field, logger))
        {
            return false;
        }
    }

    return true;
}

static bool _load_config_string(t_config *config_file, const char *key, char **field, t_log *logger)
{
    if (!config_has_property(config_file, key))
    {
        log_error(logger, "Falta la clave %s en el archivo de configuración", key);
        return false;
    }

    char *temp_value = config_get_string_value(config_file, key);
    if (!temp_value)
    {
        log_error(logger, "Error al leer el valor de %s", key);
        return false;
    }

    *field = strdup(temp_value);
    if (!*field)
    {
        log_error(logger, "Error al duplicar el string para %s", key);
        return false;
    }

    return true;
}
