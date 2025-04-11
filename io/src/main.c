
#include "./utils/Client/include/client_connection.h"

int main(int argc, char *argv[])
{
    t_log *logger = log_create("IO.log", "IO", 1, LOG_LEVEL_INFO);
    if (logger == NULL)
    {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }

    int socket_client = create_socket_client(logger, "127.0.0.1", "8003");

    op_code_t rpta;
    op_code_t op_code_falso = HANDSHAKE;

    size_t bytes;

    bytes = send(socket_client, &op_code_falso, sizeof(op_code_t), 0);
    bytes = recv(socket_client, &rpta, sizeof(op_code_t), MSG_WAITALL);
    log_info(logger, "HANDSHAKE recibido exitosamente, ya puede empezar a trabajar");
}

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

// --- Prototipos de funciones auxiliares (si no están en headers) ---
// t_config* cargar_io_config(char* path, t_log* logger); // Ejemplo
// int conectar_a_kernel(char* ip, char* puerto, t_log* logger); // Ejemplo
// bool enviar_handshake_io(int socket_servidor, char* nombre_io, t_log* logger); // Ejemplo
// void procesar_mensajes_kernel(int socket_kernel, t_log* logger); // Ejemplo, contendrá el bucle recv

// --- Variables Globales (si son necesarias) ---
// t_log* logger_io; // Podría ser global o pasarla como argumento
// t_config* config_io; // Podría ser global o pasarla

int main(int argc, char *argv[])
{

    if (argc < 3)
    { // Se espera: ./io <nombre_io> <path_config>
        fprintf(stderr, "Uso: %s <nombre_io> <path_config>\n", argv[0]);
        return EXIT_FAILURE;
    }
    char *nombre_io = argv[1];
    char *path_config = argv[2];

    //---LOGGER---
    t_log *logger_io = log_create("io.log", "IO_Module", 1, LOG_LEVEL_INFO);
    if (logger_io == NULL)
    {
        perror("IO: No se pudo crear el logger");
        return EXIT_FAILURE;
    }
    log_info(logger_io, "Logger del módulo IO [%s] inicializado.", nombre_io);

    //---ARCHIVOS DE CONFIGURACION---
    t_config *config_io = config_create(path_config);
    if (config_io == NULL)
    {
        log_error(logger_io, "No se pudo leer el archivo de configuración: %s", path_config);
        log_destroy(logger_io);
        return EXIT_FAILURE;
    }
    char *ip_kernel = config_get_string_value(config_io, "IP_KERNEL");
    char *puerto_kernel = config_get_string_value(config_io, "PUERTO_KERNEL");

    log_info(logger_io, "Configuración cargada. Conectando a Kernel en %s:%s", ip_kernel, puerto_kernel);

    // 4. Configurar Señales (Opcional pero recomendado)
    if (setup_signal_handlers(logger_io) == -1)
    {
        log_error(logger_io, "Error al configurar señales.");
        config_destroy(config_io);
        log_destroy(logger_io);
        return EXIT_FAILURE;
    }

    int socket_kernel = create_socket_client(logger_io, ip_kernel, puerto_kernel);
    if (socket_kernel == -1)
    {
        log_error(logger_io, "No se pudo conectar al Kernel.");
        config_destroy(config_io);
        log_destroy(logger_io);
        return EXIT_FAILURE;
    }
    log_info(logger_io, "Conexión con Kernel establecida (socket %d).", socket_kernel);

    if (!enviar_handshake_io(socket_kernel, nombre_io, logger_io))
    {
        log_error(logger_io, "Error al enviar el handshake al Kernel.");
        close(socket_kernel);
        config_destroy(config_io);
        log_destroy(logger_io);
        return EXIT_FAILURE;
    }
    log_info(logger_io, "Handshake enviado al Kernel con nombre: %s", nombre_io);

    // 7. Bucle Principal / Procesar Mensajes
    log_info(logger_io, "Esperando solicitudes del Kernel...");
    // Esta función contendrá el bucle while(1) con recv()
    // y manejará la desconexión o errores internos.
    procesar_mensajes_kernel(socket_kernel, logger_io);

    // Si procesar_mensajes_kernel retorna, significa que la conexión se cerró o hubo error.

    // 8. Limpieza Final
    log_info(logger_io, "Cerrando módulo IO [%s]...", nombre_io);
    // Ya no es necesario cerrar socket_kernel si procesar_mensajes_kernel lo hizo al detectar desconexión.
    // close(socket_kernel);
    config_destroy(config_io);
    log_destroy(logger_io);

    printf("Módulo IO [%s] terminado.\n", nombre_io);
    return EXIT_SUCCESS;
}

// --- Implementación de funciones auxiliares (o ponerlas en otros .c) ---

void procesar_mensajes_kernel(int socket_kernel, t_log *logger)
{
    while (1)
    {
        // 1. Recibir código de operación para saber qué quiere el Kernel
        op_code cop;
        if (recv(socket_kernel, &cop, sizeof(op_code), MSG_WAITALL) != sizeof(op_code))
        {
            log_info(logger, "El Kernel se desconectó (o hubo un error al recibir op_code).");
            close(socket_kernel); // Cerrar el socket nuestro lado
            return;               // Salir de la función (y del bucle)
        }

        // 2. Actuar según el código de operación
        switch (cop)
        {
        case IO_REQUEST: // Suponiendo que tienes un código para esto
            log_info(logger, "Recibida solicitud de IO del Kernel.");
            // Recibir el resto del mensaje (PID, tiempo de sleep)
            // ... (lógica para recibir payload) ...
            int pid;       // = deserializar_pid(buffer);
            int tiempo_ms; // = deserializar_tiempo(buffer);

            log_info(logger, "Ejecutando IO para PID %d por %d ms.", pid, tiempo_ms);
            usleep(tiempo_ms * 1000); // usleep recibe microsegundos

            log_info(logger, "IO completada para PID %d.", pid);
            // Enviar confirmación al Kernel
            if (!enviar_confirmacion_io(socket_kernel, pid, logger))
            {
                log_error(logger, "Error al enviar confirmación de IO al Kernel.");
                close(socket_kernel); // Asumir error fatal y cerrar
                return;
            }
            break;

            // case OTRO_MENSAJE_DEL_KERNEL:
            //     // ...
            //     break;

        case -1: // Podrías usar -1 si recv dio error antes y lo manejaste
            log_error(logger, "Error detectado en la comunicación con Kernel.");
            close(socket_kernel);
            return;

        default:
            log_warning(logger, "Se recibió un código de operación desconocido: %d", cop);
            // Decidir si continuar o abortar
            break;
        }
    }
}

// ... otras funciones auxiliares como conectar_a_servidor, enviar_handshake_io, etc. ...