#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>

#include "Include/kernel_config.h"
#include "Include/Communication/KernelConnections.h"
#include "Include/Communication/KernelCommunicationProtocol.h"
#include "Include/Communication/KernelMessagSerialization.h"
#include "Include/Communication/KernelSignalHandler.h"
#include "Include/kernel_structure.h"
#include "utils/utils.h"
#include "Include/start_kernel.h"
#include "Include/state_managment.h"

// =============================================================================
// FUNCIONES AUXILIARES PRIVADAS
// =============================================================================

double alpha;                 // Variable global para el valor de alpha
char *initial_process = NULL; // Archivo de pseudocódigo inicial
int initial_size = 0;         // Tamaño del proceso inicial

static bool _initialize_logger(t_log **logger)
{
    *logger = log_create("Kernel.log", "Kernel", 1, LOG_LEVEL_INFO);
    if (!*logger)
    {
        perror("Error al crear el logger del Kernel");
        return false;
    }
    return true;
}

static bool _setup_signal_handling(t_log *logger)
{
    if (setup_signal_handlers(logger) == -1)
    {
        // El error ya se logueó dentro de setup_signal_handlers
        return false;
    }

    log_debug(logger, "Manejadores de señal configurados correctamente");
    log_debug(logger, "Presiona Ctrl+C para terminar limpiamente");
    return true;
}

static bool _load_kernel_configuration(t_kernel_config **config, t_log *logger)
{
    *config = cargar_configuracion_kernel("../src/Communication/configs.config", logger);
    if (!*config)
    {
        log_error(logger, "Error al cargar la configuración del Kernel");
        return false;
    }

    log_debug(logger, "Configuración del Kernel cargada correctamente");

    return true;
}

static bool _connect_to_memory(int *socket_mem, t_kernel_config *config, t_log *logger)
{
    *socket_mem = create_mem_socket_lts(logger, config);
    create_mem_socket_mts(logger, config);
    create_mem_socket_exit(logger, config);
    create_mem_socket_dump(logger, config);

        if (*socket_mem == -1)
    {
        log_error(logger, "Error al establecer conexión con Memoria");
        return false;
    }

    // Enviar identificación del módulo a Memoria
    if (serialize_message(logger, "Hola", sizeof("Hola"), KERNEL_MODULE, *socket_mem) == -1)
    {
        log_error(logger, "Error al enviar identificación del Kernel a Memoria");
        return false;
    }

    log_debug(logger, "Conexión con Memoria establecida correctamente");
    return true;
}

static bool _start_kernel_servers(t_kernel_config *config, t_log *logger)
{
    log_debug(logger, "Iniciando servidores del Kernel...");

    if (start_kernel_server(logger, config) == -1)
    {
        log_error(logger, "Error al iniciar los servidores del Kernel");
        return false;
    }

    log_debug(logger, "Servidores del Kernel iniciados correctamente");
    return true;
}

static bool _start_kernel_scheduler(t_kernel_config *config, t_log *logger)
{
    // TODO: Reemplazar parámetros hardcodeados por valores reales
    if (start_kernel_scheduler(logger, config, initial_process, initial_size) == -1)
    {
        log_error(logger, "Error al iniciar el planificador del Kernel");
        return false;
    }

    log_debug(logger, "Planificador del Kernel iniciado correctamente");
    return true;
}

static void _cleanup_resources(int socket_mem, t_kernel_config *config, t_log *logger)
{
    log_debug(logger, "Iniciando limpieza de recursos...");

    // Señalizar a todos los hilos que deben terminar
    kernel_main_loop_running = false;

    // Despertar a todos los planificadores que puedan estar esperando en semáforos
    sem_post(&sem_lts_start_signal);
    trigger_lts_post();
    trigger_sts_post();

    // Dar tiempo para que los hilos procesen la señal de finalización
    usleep(100000); // 100ms

    // Esperar a que terminen los hilos planificadores si fueron creados
    if (lts_thread_id != 0)
    {
        log_debug(logger, "Esperando finalización del hilo LTS...");
        pthread_join(lts_thread_id, NULL);
        log_debug(logger, "Hilo LTS terminado");
    }

    if (sts_thread_id != 0)
    {
        log_debug(logger, "Esperando finalización del hilo STS...");
        pthread_join(sts_thread_id, NULL);
        log_debug(logger, "Hilo STS terminado");
    }

    if (mts_thread_id != 0)
    {
        log_debug(logger, "Esperando finalización del hilo MTS...");
        pthread_join(mts_thread_id, NULL);
        log_debug(logger, "Hilo MTS terminado");
    }

    // Cerrar socket de memoria
    if (socket_mem != -1)
    {
        close(socket_mem);
        log_debug(logger, "Conexión con Memoria cerrada");
    }

    // Liberar configuración
    if (config)
    {
        destruir_configuracion_kernel(config);
        log_debug(logger, "Configuración del Kernel liberada");
    }

    // Liberar recursos del sistema de planificadores si fueron inicializados
    destroy_state_queues_and_mutexes(logger);
    sem_destroy(&sem_lts_start_signal);
    sem_destroy(&global_sem_lts_trigger);

    // Cerrar logger
    if (logger)
    {
        log_debug(logger, "Kernel terminado correctamente");
        log_destroy(logger);
    }

    free(initial_process); // Liberar memoria del pseudocódigo inicial
    initial_process = NULL;

    printf("Kernel terminado.\n");
}

static bool _validate_arguments(int argc, char *argv[], t_log *logger)
{
    if (argc < 3)
    {
        log_error(logger, "Uso: %s <archivo_pseudocodigo> <tamaño_proceso>", argv[0]);
        log_error(logger, "Ejemplo: %s proceso_inicial.txt 1024", argv[0]);
        return false;
    }

    // Validar archivo de pseudocódigo
    initial_process = argv[1];
    if (strlen(initial_process) == 0)
    {
        log_error(logger, "El nombre del archivo de pseudocódigo no puede estar vacío");
        return false;
    }

    // Validar tamaño del proceso
    char *endptr;
    initial_size = strtol(argv[2], &endptr, 10);
    if (*endptr != '\0' || initial_size < 0)
    {
        log_error(logger, "El tamaño del proceso debe ser un número entero positivo");
        return false;
    }

    log_info(logger, "Parámetros validados - Archivo: %s, Tamaño: %d bytes",
             initial_process, initial_size);
    return true;
}

// =============================================================================
// FUNCIÓN PRINCIPAL DEL KERNEL
// =============================================================================

int main(int argc, char *argv[])
{
    t_log *logger = NULL;
    t_kernel_config *config = NULL;
    int socket_mem = -1;
    int exit_code = EXIT_SUCCESS;

    // Inicializar logger
    if (!_initialize_logger(&logger))
    {
        return EXIT_FAILURE;
    }

    // Validar argumentos de línea de comandos
    if (!_validate_arguments(argc, argv, logger))
    {
        exit_code = EXIT_FAILURE;
        goto cleanup;
    }

    // Configurar manejadores de señales
    if (!_setup_signal_handling(logger))
    {
        exit_code = EXIT_FAILURE;
        goto cleanup;
    }

    // Cargar configuración del kernel
    if (!_load_kernel_configuration(&config, logger))
    {
        exit_code = EXIT_FAILURE;
        goto cleanup;
    }
    // Declaro Alpha
    alpha = atof(config->ALFA);

    // Establecer conexión con memoria
    if (!_connect_to_memory(&socket_mem, config, logger))
    {
        exit_code = EXIT_FAILURE;
        goto cleanup;
    }

    // Iniciar servidores del kernel
    if (!_start_kernel_servers(config, logger))
    {
        exit_code = EXIT_FAILURE;
        goto cleanup;
    }

    // Iniciar planificador del kernel
    if (!_start_kernel_scheduler(config, logger))
    {
        log_error(logger, "Error al iniciar el planificador del Kernel.");
        // No es crítico, continuamos
    }

    log_debug(logger, "Kernel iniciado correctamente. Esperando señal de terminación...");

    // Esperar señal de terminación
    wait_for_exit_signal();

    log_debug(logger, "Señal de terminación recibida. Iniciando cierre del Kernel...");

cleanup:
    _cleanup_resources(socket_mem, config, logger);
    return exit_code;
}
