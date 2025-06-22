#include "../Include/Communication/Kernel_keyboard_signal_handlers.h"

static volatile sig_atomic_t exit_request_received = 0;

// --- Manejador de Señales interno ---
static void signal_handler(int signum)
{
    exit_request_received = 1;
    write(STDOUT_FILENO, "\nSeñal recibida, iniciando cierre...\n", 35);
}

int setup_signal_handlers(t_log *logger)
{
    struct sigaction sa;

    // Configurar la estructura sigaction
    sa.sa_handler = signal_handler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);

    // Registrar para SIGINT (Ctrl+C)
    if (sigaction(SIGINT, &sa, NULL) == -1)
    {
        if (logger)
        {
            log_error(logger, "Error al registrar el manejador para SIGINT");
        }
        else
        {
            perror("Error sigaction(SIGINT)");
        }
        return -1;
    }

    // Registrar para SIGTERM (terminación estándar)
    if (sigaction(SIGTERM, &sa, NULL) == -1)
    {
        if (logger)
        {
            log_error(logger, "Error al registrar el manejador para SIGTERM");
        }
        else
        {
            perror("Error sigaction(SIGTERM)");
        }

        return -1;
    }

    if (logger)
    {
        log_debug(logger, "Manejadores de señales SIGINT y SIGTERM registrados por el módulo signals.");
    }

    return 0;
}

void wait_for_exit_signal(void)
{
    while (!exit_request_received)
    {
        pause();
    }
}