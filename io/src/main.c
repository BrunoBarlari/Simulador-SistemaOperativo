
#include "./utils/Client/include/client_connection.h"
#include "./Include/IoCommunicationProtocol.h"
#include"./Include/IoConnections.h"

#include <stdio.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <unistd.h> // Para close()
#include <string.h>
// --- Incluye tus propios módulos ---
// #include "config_io.h"    // Para cargar la config específica de IO (si lo separaste)
#include "client_utils.h" // Para funciones como conectar_a_servidor (si lo separaste)
#include "comms_io.h"     // Para funciones como enviar_handshake_io, recibir_paquete_kernel, enviar_confirmacion_io (si lo separaste)
#include "signals.h"      // Para setup_signal_handlers y wait_for_exit_signal (si quieres cierre limpio)

// int conectar_a_kernel(char* ip, char* puerto, t_log* logger); // Ejemplo
// bool enviar_handshake_io(int socket_servidor, char* nombre_io, t_log* logger); // Ejemplo

int main(int argc, char *argv[])
{
    char *ip_kernel = config_get_string_value(config_io, "IP_KERNEL");
    char *puerto_kernel = config_get_string_value(config_io, "PUERTO_KERNEL");
    char *nombre_io = argv[1];
    char *path_config = argv[2];
    int socket_kernel;

    t_log *logger_io = log_create("io.log", "IO_Module", 1, LOG_LEVEL_INFO);
    t_config *config_io = config_create(path_config);

    if (argc < 3)
    { // Se espera: ./io <nombre_io> <path_config>
        fprintf(stderr, "Uso: %s <nombre_io> <path_config>\n", argv[0]);
        return EXIT_FAILURE;
    }

    log_info(logger_io, "Configuración cargada. Conectando a Kernel en %s:%s", ip_kernel, puerto_kernel);

    // TODO: Implementar manejo de señales para cierre limpio

    socket_kernel = create_socket_client(logger_io, ip_kernel, puerto_kernel);
    if (socket_kernel == -1)
    {
        close_connections(logger_io, socket_kernel, config_io);
        return EXIT_FAILURE;
    }

    log_info(logger_io, "Conexión con Kernel establecida (socket %d).", socket_kernel);

    // -- PRIMER MENSAJE AL KERNEL --
    if (send_handshake(logger_io, socket_kernel) == -1)
    {
        close_connections(logger_io, socket_kernel, config_io);
        return EXIT_FAILURE;
    }

    log_info(logger_io, "Handshake enviado al Kernel con nombre: %s", nombre_io);

    log_info(logger_io, "Esperando solicitudes del Kernel...");
    handle_kernel_messages(logger_io, socket_kernel);

    close_connections(logger_io, socket_kernel, config_io);
    return EXIT_SUCCESS;
}

void close_connections(t_log *logger, int socket, t_config *config)
{
    log_info(logger, "Cerrando conexiones...");
    close(socket_kernel);
    config_destroy(config_io);
    log_destroy(logger_io);
}