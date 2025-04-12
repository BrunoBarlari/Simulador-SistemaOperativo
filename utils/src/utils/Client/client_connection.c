#include "utils/Client/include/client_connection.h"

int create_socket_client(t_log *logger, char *ip, char *port, int *socket_client)
{
    struct addrinfo hints, *server_info;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    if (getaddrinfo(ip, port, &hints, &server_info) != 0)
    {
        log_error(logger, "Error al obtener la dirección del servidor");
        return -1;
    }

    *socket_client = socket(server_info->ai_family,
                            server_info->ai_socktype,
                            server_info->ai_protocol);

    if (*socket_client == -1)
    {
        log_error(logger, "Error al crear el socket del cliente");
        freeaddrinfo(server_info);
        return -1;
    }

    if (connect(*socket_client, server_info->ai_addr, server_info->ai_addrlen) == -1)
    {
        log_error(logger, "Error al conectar al servidor");
        freeaddrinfo(server_info);
        close(*socket_client);
        return -1;
    }

    freeaddrinfo(server_info);
    log_info(logger, "Cliente conectado a %s:%s", ip, port);
    return *socket_client != -1;
}

