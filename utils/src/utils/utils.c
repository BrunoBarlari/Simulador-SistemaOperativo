#include "utils.h"


char* get_config(char* path, char* value, t_log* logger) {
    t_config* config = config_create(path);

    if (config == NULL) {
        log_error(logger, "No se pudo leer el archivo de configuracion: %s", path);
        return NULL;
    }

    char* valor_a_guardar = config_get_string_value(config, value);
    config_destroy(config);

    return valor_a_guardar;
}

/*
void close_connections(t_log *logger, int socket, t_config *config)
{
    log_info(logger, "Cerrando conexiones...");
    close(socket_kernel);
    config_destroy(config_io);
    log_destroy(logger_io);
}

*/