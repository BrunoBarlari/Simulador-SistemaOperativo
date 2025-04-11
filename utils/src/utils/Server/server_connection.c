#include "utils/Server/include/server_connection.h"
#include <netdb.h>

int create_socket_server(t_log *logger, char *ip, char *port)
{
    int socket_servidor;
    struct addrinfo hints, *server_info;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    getaddrinfo(NULL, port, &hints, &server_info);

    bool conectado = false;

    for (struct addrinfo *p = server_info; p != NULL; p = p->ai_next)
    {
        socket_servidor = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
        if (socket_servidor == -1)
        {
            log_error(logger, "Error al crear el socket de escucha");
            continue;
        }

        if (bind(socket_servidor, p->ai_addr, p->ai_addrlen) == 0)
        {
            conectado = true;
            break;
        }

        close(socket_servidor);
    }

    freeaddrinfo(server_info);

    if (!conectado)
    {
        log_error(logger, "No se pudo bindear el socket");
        return -1;
    }

    listen(socket_servidor, SOMAXCONN);
    log_info(logger, "Socket escuchando en %s:%s\n", ip, port);

    return socket_servidor;
}

// Acepta una conexión entrante
int wait_clients(t_log *logger, int socket_servidor)
{
    int socket_conexion = accept(socket_servidor, NULL, NULL);
    if (socket_conexion == -1)
    {
        log_error(logger, "Error al aceptar la conexión entrante");
    }
    else
    {
        log_info(logger, "Cliente conectado");
    }
    return socket_conexion;
}

// Atiende a los clientes en hilos separados
int handle_clients(t_log *logger, int socket_servidor)
{
    int socket_conexion = wait_clients(logger, socket_servidor);

    if (socket_conexion != -1)
    {
        pthread_t thread;
        t_conexion_args *args = malloc(sizeof(t_conexion_args));
        args->logger = logger;
        args->socket_conexion = socket_conexion;

        pthread_create(&thread, NULL, (void *)process_connections, (void *)args);
        pthread_detach(thread);
        return 1;
    }

    return 0;
}

// Hilo que atiende los mensajes del cliente
void process_connections(void *args)
{
    t_conexion_args *conexion_args = (t_conexion_args *)args;
    t_log *logger = conexion_args->logger;
    int socket_conexion = conexion_args->socket_conexion;
    free(conexion_args);
    log_info(logger, "HILO TRABAJANDO");

    op_code_t op_code;
    size_t bytes;

    while (socket_conexion != -1)
    {

        bytes = recv(socket_conexion, &op_code, sizeof(op_code_t), MSG_WAITALL);
        if (bytes == 0)
        { // HAY QUE FIJARSE SI EN ALGUN LADO SE DESCONECTA LA CONEXION PORQUE ESTE WHILE SE HACE INFINITAMENTE Y CAPAZ OCUPA MUCHA MEMORIA
            op_code = WAITING;
        }

        switch (op_code)
        {
        case WAITING:
            break;

        case HANDSHAKE:
            log_info(logger, "Handshake recibido");
            op_code_t rpta = HANDSHAKE;
            send(socket_conexion, &rpta, sizeof(op_code_t), 0);
            log_info(logger, "HANDSHAKE enviado al cliente");
            break;

        default:
            log_error(logger, "Error: op_code no reconocido");
            break;
        }
    }
}

void liberar_conexion(int *socket)
{
    close(*socket);
    *socket = -1;
}
