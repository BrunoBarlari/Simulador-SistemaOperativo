#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>

#include "Include/kernel_config.h"
#include "Include/Communication/KernelConnections.h"
#include "Include/Communication/KernelCommunicationProtocol.h"
#include "Include/Communication/KernelMessagSerialization.h"
#include "Include/kernel_structure.h"
#include "utils/utils.h"
#include "Include/start_kernel.h"
#include "Include/state_managment.h"

int main(int argc, char *argv[])
{

    // int *socket_mem;
    // int *socket_cpu_dispatch;
    // int *socket_cpu_interrupt;

    // if (argc < 2)
    // {
    //     fprintf(stderr, "Uso: %s <archivo_instrucciones>\n", argv[0]);
    //     return EXIT_FAILURE;
    // }

    // char *archivo_instrucciones = argv[1];
    // int process_size = atoi(argv[2]);

    t_log *logger = log_create("Kernel.log", "Kernel", 1, LOG_LEVEL_INFO);
    if (logger == NULL)
    {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }

    // --- Configurar Señales (ahora llama a la función del módulo) ---
    if (setup_signal_handlers(logger) == -1)
    {
        // El error ya se logueó dentro de setup_signal_handlers
        log_destroy(logger);
        return EXIT_FAILURE;
    }
    log_debug(logger, "Presiona Ctrl+C para terminar limpiamente.");

    // Cargar configuración
    t_kernel_config *config = cargar_configuracion_kernel("./src/Communication/configs.config", logger);
    if (config == NULL)
    {
        log_error(logger, "Error al cargar la configuración del Kernel.");
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Conectar memoria
    int socket_mem = create_mem_socket(logger, config);
    if (socket_mem == -1)
    {
        log_error(logger, "Error al conectar con memoria.");
        destruir_configuracion_kernel(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    if (serialize_message(logger, "Hola", sizeof("Hola"), KERNEL_MODULE, socket_mem) == -1)
    {
        log_error(logger, "Error al enviar el nombre del Kernel a mem");
        destruir_configuracion_kernel(config);
        log_destroy(logger);
        return false;
    }

    // Iniciar los servidores
    log_debug(logger, "Iniciando servidores del Kernel...");
    if (start_kernel_server(logger, config) == -1)
    {
        log_error(logger, "Error al iniciar los servidores.");
        close(socket_mem);
        destruir_configuracion_kernel(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Servidores del Kernel iniciados correctamente. Esperando señal de terminación...");

    if (start_kernel_scheduler(logger, config, "HOLAAA", 2) == -1)
    {
        log_error(logger, "Error al iniciar el planificador del Kernel.");
    }

    wait_for_exit_signal();

    // --- Limpieza Final ---
    log_debug(logger, "Señal de terminación recibida. Cerrando Kernel...");

    // ... (Lógica de cierre de hilos y liberación de recursos) ...
    close(socket_mem);
    destruir_configuracion_kernel(config);
    log_destroy(logger);
    printf("Kernel terminado.\n");
    return EXIT_SUCCESS;
}