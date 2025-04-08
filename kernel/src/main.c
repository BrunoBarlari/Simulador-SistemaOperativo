#include "utils/Server/include/server_connection.h"

int main()
{

    t_log *logger = log_create("server.log", "Server", 1, LOG_LEVEL_INFO);

    int socket_server = create_socket_server(logger, "127.0.0.1", "8080");

    while (1)
    {
        handle_clients(logger, socket_server);
    }

    log_destroy(logger);

    return 0;
}