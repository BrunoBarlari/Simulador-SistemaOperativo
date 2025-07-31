#include "include/server_connection.h"
#include <netdb.h>
#include <pthread.h>
#include "../utils.h"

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

// // Acepta una conexión entrante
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

// // Atiende a los clientes en hilos separados
// int handle_clients(t_log *logger, int socket_servidor)
// {
//     int socket_conexion = wait_clients(logger, socket_servidor);

//     if (socket_conexion != -1)
//     {
//         pthread_t thread;
//         t_conexion_args *args = malloc(sizeof(t_conexion_args));
//         args->logger = logger;
//         args->socket_conexion = socket_conexion;

//         pthread_create(&thread, NULL, (void *)process_connections, (void *)args);
//         pthread_detach(thread);
//         return 1;
//     }

//     return 0;
// }

// void process_connections(void *args)
// {
//     t_conexion_args *conexion_args = (t_conexion_args *)args;
//     t_log *logger = conexion_args->logger;
//     int socket_conexion = conexion_args->socket_conexion;
//     free(conexion_args);
//     log_info(logger, "Entro al process");

//     op_code_t op_code;

//     while (socket_conexion != -1)
//     {
//         if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) == 0)
//         {
//             log_error(logger, "Error al recibir el mensaje del cliente, desconectando...");
//             return;
//         }

//         switch (op_code)
//         {
//         case KERNEL_MODULE:

//             log_info(logger, "Kernel conectado");

//             deserialize_message(socket_conexion, logger);


//             // log_info(logger, "Handshake de %s recibido", name);
//             break;

//         case HANDSHAKEMEMORIA:
            
//             log_info(logger, "CPU conectado");
//             break;

//         default:

//             log_error(logger, "Error: op_code no reconocido");
//             break;
//         }
//     }

// }

