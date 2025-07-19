#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>

#include "utils/Client/include/client_connection.h"
#include "Include/IoCommunicationProtocol.h"
#include "Include/IoConnections.h"
#include "Include/io_config.h"
// #include "../../kernel/src/Include/Communication/KernelMessagSerialization.h"

// Function prototype for close_connections since it's not in utils.h
void close_connections(t_log *logger, int socket, t_config *config);

int main(int argc, char *argv[])
{
    // Validar argumentos de línea de comandos
    if (argc < 2)
    {
        fprintf(stderr, "Uso: %s <nombre_io>\n", argv[0]);
        fprintf(stderr, "Ejemplo: %s TECLADO\n", argv[0]);
        return EXIT_FAILURE;
    }

    char *nombre_io = argv[1];
    int socket_kernel;
    // char *path_config = argv[2];

    t_log *logger_io = log_create("io.log", "IO_Module", 1, LOG_LEVEL_TRACE);

    // Cargar configuración desde el archivo
    t_io_config *config_io = cargar_configuracion_io("src/configs.config", logger_io);
    if (config_io == NULL)
    {
        log_error(logger_io, "Error al cargar la configuración");
        log_destroy(logger_io);
        return EXIT_FAILURE;
    }

    log_debug(logger_io, "Configuración cargada para dispositivo: %s", nombre_io);
    log_debug(logger_io, "Conectando a Kernel en %s:%s", config_io->IP_KERNEL, config_io->PUERTO_KERNEL);

    //  TODO: Implementar manejo de señales para cierre limpio

    create_socket_client(logger_io, config_io->IP_KERNEL, config_io->PUERTO_KERNEL, &socket_kernel); // Devuelve la conexion al server

    // -- PRIMER MENSAJE AL KERNEL --
    if (!send_IoName(logger_io, &socket_kernel, nombre_io))
    {
        close_connections(logger_io, socket_kernel, NULL);
        destruir_configuracion_io(config_io);
        return EXIT_FAILURE;
    }

    log_debug(logger_io, "Handshake enviado al Kernel con nombre: %s", nombre_io); // TODO: cambiar teclado por lo que le pase por terminal

    // TODO: hacer un recv que se quede a la espera de lo enviado por el kernel

    log_debug(logger_io, "Esperando solicitudes del Kernel...");

    while (1)
    {
        io_pre_received_t *recv = deserialize_io_time(socket_kernel); // Error
        if (!recv)
        {
            log_error(logger_io, "Error al deserializar mensaje del Kernel");
            break;
        }

        log_debug(logger_io, "Inicio de IO: ## PID: %i - Inicio de IO - Tiempo:%i", recv->pid, recv->time); // Segmentation fault
        usleep(recv->time);                                                                                 // Simular el tiempo de IO
        log_debug(logger_io, "Finalización de IO: ## PID: %d - Fin de IO", recv->pid);
        serialize_ended(recv->pid, nombre_io, 1, socket_kernel);

        // Liberar memoria del mensaje recibido
        free_io_pre_received(recv);
    }

    // handle_kernel_messages(logger_io,&socket_kernel);

    // Liberar recursos
    close_connections(logger_io, socket_kernel, NULL);
    destruir_configuracion_io(config_io);
    return EXIT_SUCCESS;
}

// Función para cerrar conexiones
void close_connections(t_log *logger, int socket, t_config *config)
{
    log_debug(logger, "Cerrando conexiones...");
    close(socket);
    if (config != NULL)
    {
        config_destroy(config);
    }
    log_destroy(logger);
}