
#include "./utils/Client/include/client_connection.h"
#include "./Include/IoCommunicationProtocol.h"
#include "./Include/IoConnections.h"

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <unistd.h>
#include <string.h>

int main(int argc, char *argv[])
{
    // char *nombre_io = argv[1];
    // char *path_config = argv[2];
    int socket_kernel;

    t_log *logger_io = log_create("io.log", "IO_Module", 1, LOG_LEVEL_INFO);
    // t_config *config_io = config_create(path_config);
    // char *ip_kernel = config_get_string_value(config_io, "IP_KERNEL");
    // char *puerto_kernel = config_get_string_value(config_io, "PUERTO_KERNEL");

    char *ip_kernel = "127.0.0.1";
    char *puerto_kernel = "8003";

    // if (argc < 3)
    // { // Se espera: ./io <nombre_io> <path_config>
    //     fprintf(stderr, "Uso: %s <nombre_io> <path_config>\n", argv[0]);
    //     return EXIT_FAILURE;
    // }

    log_info(logger_io, "Configuración cargada. Conectando a Kernel en %s:%s", ip_kernel, puerto_kernel);
    // TODO: Implementar funcion de get configs que guarde en variable el nombre pasado
    // get_config(char *path, char*value, &valor_a_guardar);
    // get_config(path_config, "IP_KERNEL", &Ip_kernel);

    //  TODO: Implementar manejo de señales para cierre limpio

    create_socket_client(logger_io, ip_kernel, puerto_kernel, &socket_kernel); // Devuelve la conexion al server

    log_info(logger_io, "Conexión con Kernel establecida (socket %d).", socket_kernel);

    // -- PRIMER MENSAJE AL KERNEL --
    if (send_IoName(logger_io, socket_kernel, "TECLADO") == -1)
    {
        // close_connections(logger_io, socket_kernel, config_io);
        return EXIT_FAILURE;
    }

    log_info(logger_io, "Handshake enviado al Kernel con nombre: %s", "TECLADO"); // TODO: cambiar

    log_info(logger_io, "Esperando solicitudes del Kernel...");
    // handle_kernel_messages(logger_io, socket_kernel);

    // close_connections(logger_io, socket_kernel, config_io);
    return EXIT_SUCCESS;
}

// TODO: Mover a utils
void close_connections(t_log *logger, int socket, t_config *config)
{
    log_info(logger, "Cerrando conexiones...");
    close(socket);
    config_destroy(config);
    log_destroy(logger);
}