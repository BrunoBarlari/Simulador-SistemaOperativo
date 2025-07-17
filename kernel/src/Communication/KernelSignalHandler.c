#include "../Include/Communication/KernelSignalHandler.h"

static volatile sig_atomic_t exit_request_received = 0;

static void signal_handler(int signum)
{
    exit_request_received = 1;
    write(STDOUT_FILENO, "\nSeñal recibida, iniciando cierre...\n", 35);
}

int setup_signal_handlers(t_log *logger)
{
    struct sigaction sa;

    sa.sa_handler = signal_handler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);

    if (sigaction(SIGWINCH, &sa, NULL) == -1)
    {
        if (logger)
        {
            log_error(logger, "Error al registrar el manejador para SIGWINCH");
        }
        else
        {
            perror("Error sigaction(SIGWINCH)");
        }
        return -1;
    }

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
        log_debug(logger, "Manejadores de señales SIGWINCH y SIGTERM registrados correctamente.");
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

bool is_exit_requested(void)
{
    return exit_request_received;
}