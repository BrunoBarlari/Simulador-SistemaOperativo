
#include "./utils/Client/include/client_connection.h"
#include "./Include/IoCommunicationProtocol.h"
#include "./Include/IoConnections.h"
#include "../../utils/src/utils/utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <unistd.h>
#include <string.h>

int main(int argc, char *argv[])
{
    char *nombre_io = "TECLADO"; // argv[1]
    int socket_kernel;
    // char *path_config = argv[2];

    t_log *logger_io = log_create("io.log", "IO_Module", 1, LOG_LEVEL_INFO);

    char *ip_kernel = get_config("src/configs.config", "IP_KERNEL", logger_io);
    char *puerto_kernel = get_config("src/configs.config", "PUERTO_KERNEL", logger_io);

    // if (argc < 3)
    // { // Se espera: ./io <nombre_io>
    //     fprintf(stderr, "Uso: %s <nombre_io>\n", argv[0]);
    //     return EXIT_FAILURE;
    // }

    log_info(logger_io, "Configuración cargada. Conectando a Kernel en %s:%s", ip_kernel, puerto_kernel);

    //  TODO: Implementar manejo de señales para cierre limpio

    create_socket_client(logger_io, ip_kernel, puerto_kernel, &socket_kernel); // Devuelve la conexion al server

    // -- PRIMER MENSAJE AL KERNEL --
    if (send_IoName(logger_io, socket_kernel, nombre_io) == -1)
    {
        // close_connections(logger_io, socket_kernel, config_io);
        return EXIT_FAILURE;
    }

    log_info(logger_io, "Handshake enviado al Kernel con nombre: %s", nombre_io); // TODO: cambiar teclado por lo que le pase por terminal

    // TODO: hacer un recv que se quede a la espera de lo enviado por el kernel

    log_info(logger_io, "Esperando solicitudes del Kernel...");

    sleep(15);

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