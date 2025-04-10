#include "utils/Server/include/server_connection.h"


int socket_escucha_cpu_dispatch;
int socket_escucha_cpu_interrupt;
int socket_escucha_io;

int main()
{

    t_log *logger = log_create("server.log", "Server", 1, LOG_LEVEL_INFO);

    if(!generate_server_connections(logger, &socket_escucha_cpu_dispatch, &socket_escucha_cpu_interrupt, &socket_escucha_io))
    {
        log_error(logger, "Error al crear los sockets del servidor");
        
        return -1;
    }

   

    log_destroy(logger);

    return 0;
}