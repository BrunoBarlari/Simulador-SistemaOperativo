#include "./Include/Communication/KernelConnections.h"
#include "./Include/Communication/KernelCommunicationProtocol.h"
#include "./Include/Communication/KernelMessagSerialization.h"
#include "../../kernel/src/Include/Communication/KernelCommunicationProtocol.h"

int main()
{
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
    log_info(logger, "Presiona Ctrl+C para terminar limpiamente.");

    // Cargar configuración
    // ...

    // Iniciar los servidores
    log_info(logger, "Iniciando servidores del Kernel...");
    if (start_kernel_server(logger /*, config */) == -1)
    {
        log_error(logger, "Error al iniciar los servidores.");
        // ... (cleanup config) ...
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Servidores del Kernel iniciados correctamente. Esperando señal de terminación...");

    wait_for_exit_signal();

    // --- Limpieza Final ---
    log_info(logger, "Señal de terminación recibida. Cerrando Kernel...");

    // ... (Lógica de cierre de hilos y liberación de recursos) ...

    log_destroy(logger);
    printf("Kernel terminado.\n");
    return EXIT_SUCCESS;
}