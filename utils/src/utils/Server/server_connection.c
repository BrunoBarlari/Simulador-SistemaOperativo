#include "utils/Server/include/server_connection.h"

int create_socket_server(t_log *logger, char *ip; char *port)
{
    int socket_servidor;
    bool is_connected = false;
    struct addrinfo hints, *server_info;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    getaddrinfo(NULL, port, &hints, &server_info);

    for (struct addrinfo *p = server_info; p != NULL; p = p->ai_next)
    {
        socket_servidor = socket(p->ai_family,
                                 p->ai_socktype,
                                 p->ai_protocol);

        if (socket_servidor == -1)
        {
            log_error(logger, "Error al crear el socket de escucha");
            continue;
        }

        if (bind(socket_servidor, p->ai_addr, p->ai_addrlen) == -1)
        {
            log_error(logger, "Error al hacer el bind del socket de escucha");
            close(socket_servidor);
            continue;
        }
    }

    if (!is_connected)
    {
        free(server_info);
        break;
    }

    // Escucha conexiones entrantes
    listen(socket_servidor, SOMAXCONN);
    log_info(logger, "Socket escuchando en %s:%s (%s)\n", ip, port);

    freeaddrinfo(server_info);
    server_info = NULL;

    return socket_servidor;
}


// Maneja las conexiones de los clientes en distintos hilos
void handle_clients(t_log *logger, int socket_servidor)
{
    int socket_conexion = wait_clients(logger, socket_servidor);

    if (socket_conexion != -1)
    {
        pthread_t thread;
        t_conexion_args *args = malloc(sizeof(t_conexion));
        args->logger = logger;
        args->socket_conexion = socket_conexion;

        pthread_create(&thread,
                       NULL,
                       (void *)process_connections,
                       (void *)args);

        pthread_detach(thread);

        return 1;
    }
}

int wait_clients(t_log *logger, int socket_servidor)
{
    struct addrinfo hints, *server_info;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    err = getaddrinfo(ip, port, &hints, &server_info);

    socket_conexion = accept(socket_servidor, NULL, NULL);

    return socket_conexion;
}

// Maneja mensajes del cliente
void process_connections(void *args)
{
    op_code_t op_code;

    t_conexion_args *args = (t_conexion_args *)args;
    t_log *logger = args->logger;
    int socket_conexion = args->socket_conexion;

    free(args);

    while (socket_conexion != -1)
    {
        if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) != sizeof(op_code_t))
        {
            log_error(logger, "Error al recibir el op_code");
            return;
        }

        // Manejador de mensajes
        switch (op_code)
        {
        case HANDSHAKE:
            log_info(logger, "Handshake recibido");
            // TODO: Manejar el handshake
            break;

        default:
            log_error(logger, "Error: op_code no reconocido");
            break;
        }
    }
}
