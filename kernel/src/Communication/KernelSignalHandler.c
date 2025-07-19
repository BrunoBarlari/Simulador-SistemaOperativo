#include "../Include/Communication/KernelSignalHandler.h"
#include <sys/signalfd.h>
#include <errno.h>

static volatile sig_atomic_t exit_request_received = 0;

static void signal_handler(int signum)
{
    exit_request_received = 1;
    write(STDOUT_FILENO, "\nSeñal recibida, iniciando cierre...\n", 37);
}

int setup_signal_handlers(t_log *logger)
{
    // Bloquear señales en todos los hilos excepto el principal
    sigset_t signal_set;
    sigemptyset(&signal_set);
    sigaddset(&signal_set, SIGINT);
    sigaddset(&signal_set, SIGTERM);

    // Bloquear estas señales para todos los hilos
    if (pthread_sigmask(SIG_BLOCK, &signal_set, NULL) != 0)
    {
        if (logger)
        {
            log_error(logger, "Error al bloquear señales para hilos: %s", strerror(errno));
        }
        return -1;
    }

    // Configurar manejador para el hilo principal
    struct sigaction sa;
    sa.sa_handler = signal_handler;
    sa.sa_flags = SA_RESTART; // Reiniciar syscalls interrumpidas
    sigemptyset(&sa.sa_mask);

    if (sigaction(SIGINT, &sa, NULL) == -1)
    {
        if (logger)
        {
            log_error(logger, "Error al registrar el manejador para SIGINT: %s", strerror(errno));
        }
        return -1;
    }

    if (sigaction(SIGTERM, &sa, NULL) == -1)
    {
        if (logger)
        {
            log_error(logger, "Error al registrar el manejador para SIGTERM: %s", strerror(errno));
        }
        return -1;
    }

    // Desbloquear señales solo en el hilo principal
    if (pthread_sigmask(SIG_UNBLOCK, &signal_set, NULL) != 0)
    {
        if (logger)
        {
            log_error(logger, "Error al desbloquear señales en hilo principal: %s", strerror(errno));
        }
        return -1;
    }

    if (logger)
    {
        log_debug(logger, "Manejadores de señales SIGINT y SIGTERM registrados correctamente.");
        log_debug(logger, "Señales bloqueadas para hilos secundarios.");
    }

    return 0;
}

void wait_for_exit_signal(void)
{
    // Usar un bucle más robusto con sleep corto para verificar la señal
    while (!exit_request_received)
    {
        usleep(100000); // Dormir 100ms y verificar la bandera
    }

    // Dar tiempo para que el manejador complete su trabajo
    usleep(10000);
}

bool is_exit_requested(void)
{
    return exit_request_received;
}