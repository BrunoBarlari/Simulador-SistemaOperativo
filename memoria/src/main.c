#include "./utils/Server/include/server_connection.h"

int main(int argc, char *argv[])
{
    t_log *logger = log_create("Memory.log", "Memory", 1, LOG_LEVEL_INFO);
    if (logger == NULL)
    {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }

    int socket_servidor = create_socket_server(logger, "127.0.0.1", "8003");

    while (handle_clients(logger, socket_servidor))
    {
    }
}