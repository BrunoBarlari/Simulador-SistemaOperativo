#include "utils.h"

char *get_config(char *path, char *value, t_log *logger)
{
    t_config *config = config_create(path);

    if (config == NULL)
    {
        log_error(logger, "No se pudo leer el archivo de configuracion: %s", path);
        return NULL;
    }

    return config_get_string_value(config, value);
}

/*

void close_connections(t_log *logger, int socket, t_config *config)
{
    log_info(logger, "Cerrando conexiones...");
    close(socket);
    config_destroy(config);
    log_destroy(logger);
}
*/
