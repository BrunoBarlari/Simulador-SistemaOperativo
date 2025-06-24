#include "Include/start_kernel.h"

// ==================== VARIABLES GLOBALES ====================
pthread_t lts_thread_id, sts_thread_id, mts_thread_id;
lts_args_t lts_args;
sts_args_t sts_args;
mts_args_t mts_args;

sem_t sem_lts_start_signal;           // Semáforo para la señal del Enter
sem_t global_sem_lts_trigger;         // Semáforo para activar el LTS ante nuevos procesos o liberación de memoria
bool kernel_main_loop_running = true; // Flag para controlar los bucles de los hilos

// ==================== FUNCIONES AUXILIARES ====================

static int initialize_kernel_semaphores(t_log *logger)
{
    // Inicializar semáforo para la señal del LTS (Enter)
    if (sem_init(&sem_lts_start_signal, 0, 0) != 0)
    {
        log_error(logger, "Error al inicializar sem_lts_start_signal");
        return EXIT_FAILURE;
    }
    log_debug(logger, "Semáforo de inicio para LTS inicializado correctamente");

    // Inicializar semáforo de activación del LTS
    if (sem_init(&global_sem_lts_trigger, 0, 0) != 0)
    {
        log_error(logger, "Error al inicializar global_sem_lts_trigger");
        sem_destroy(&sem_lts_start_signal);
        return EXIT_FAILURE;
    }
    log_debug(logger, "Semáforo de activación para LTS inicializado correctamente");

    return EXIT_SUCCESS;
}

static void cleanup_kernel_resources(t_log *logger)
{
    log_debug(logger, "Finalizando Kernel y liberando recursos...");

    destroy_state_queues_and_mutexes(logger);
    sem_destroy(&sem_lts_start_signal);
    sem_destroy(&global_sem_lts_trigger);

    log_debug(logger, "Recursos liberados. Kernel finalizado.");
}

static int create_initial_processes(t_log *logger, t_kernel_config *kernel_config,
                                    char *initial_pseudocode_file, int initial_process_size)
{
    // Crear procesos iniciales
    t_pcb *initial_process = create_pcb(initial_pseudocode_file, 2, kernel_config, logger);  // PID 0
    t_pcb *initial_process1 = create_pcb(initial_pseudocode_file, 1, kernel_config, logger); // PID 1
    t_pcb *initial_process2 = create_pcb(initial_pseudocode_file, 3, kernel_config, logger); // PID 2

    if (initial_process == NULL)
    {
        log_error(logger, "No se pudo crear el proceso inicial");
        return EXIT_FAILURE;
    }

    log_debug(logger, "Proceso inicial (PID %d) creado - Archivo: %s, Tamaño: %d",
              initial_process->pid, initial_process->pseudocode_file, initial_process->size);

    // TODO: Encolar procesos en NEW
    log_debug(logger, "Procesos iniciales encolados en NEW y LTS notificado");

    return EXIT_SUCCESS;
}

static void configure_scheduler_args(t_log *logger, t_kernel_config *kernel_config)
{
    // Configurar argumentos para LTS
    lts_args.logger = logger;
    lts_args.kernel_config = kernel_config;
    lts_args.sem_lts_can_start = &sem_lts_start_signal;
    lts_args.kernel_running_flag = &kernel_main_loop_running;

    // Configurar argumentos para STS
    sts_args.logger = logger;
    sts_args.kernel_config = kernel_config;
    sts_args.kernel_running_flag = &kernel_main_loop_running;
    // TODO: sts_args.ready_queue = READY_queue; (y demás colas, mutexes, semáforos que necesite)

    // Configurar argumentos para MTS
    mts_args.logger = logger;
    mts_args.kernel_config = kernel_config;
    mts_args.kernel_running_flag = &kernel_main_loop_running;
    // TODO: mts_args.blocked_queue = BLOCKED_queue; (y demás colas, mutexes, semáforos que necesite)

    log_debug(logger, "Argumentos para hilos planificadores configurados");
}

static int start_long_term_scheduler(t_log *logger)
{
    log_debug(logger, "Iniciando hilo del Planificador de Largo Plazo...");

    if (pthread_create(&lts_thread_id, NULL, long_term_scheduler_loop, &lts_args) != 0)
    {
        log_error(logger, "Error al crear el hilo del Planificador de Largo Plazo");
        return EXIT_FAILURE;
    }

    log_debug(logger, "Presione Enter para iniciar la planificación de Largo Plazo...");
    getchar();
    sem_post(&sem_lts_start_signal);
    log_debug(logger, "Señal enviada para iniciar el Planificador de Largo Plazo");

    return EXIT_SUCCESS;
}

static int start_short_term_scheduler(t_log *logger)
{
    log_debug(logger, "Iniciando hilo del Planificador de Corto Plazo...");

    if (pthread_create(&sts_thread_id, NULL, short_term_scheduler_loop, &sts_args) != 0)
    {
        log_error(logger, "Error al crear el hilo del Planificador de Corto Plazo");

        // Cleanup en caso de error
        kernel_main_loop_running = false;
        sem_post(&sem_lts_start_signal);
        pthread_join(lts_thread_id, NULL);

        return EXIT_FAILURE;
    }

    return EXIT_SUCCESS;
}

static int start_medium_term_scheduler(t_log *logger)
{
    // TODO: Implementar cuando sea necesario
    /*
    log_debug(logger, "Iniciando hilo del Planificador de Mediano Plazo...");

    if (pthread_create(&mts_thread_id, NULL, medium_term_scheduler_loop, &mts_args) != 0) {
        log_error(logger, "Error al crear el hilo del Planificador de Mediano Plazo");

        kernel_main_loop_running = false;
        sem_post(&sem_lts_start_signal);
        pthread_join(lts_thread_id, NULL);
        pthread_join(sts_thread_id, NULL);

        return EXIT_FAILURE;
    }
    */

    return EXIT_SUCCESS;
}

static void wait_for_schedulers_completion(t_log *logger)
{
    log_debug(logger, "Kernel listo. Esperando finalización de planificadores...");

    // Esperar finalización de hilos planificadores
    pthread_join(lts_thread_id, NULL);
    log_debug(logger, "Hilo del Planificador de Largo Plazo finalizado");

    pthread_join(sts_thread_id, NULL);
    log_debug(logger, "Hilo del Planificador de Corto Plazo finalizado");

    pthread_join(mts_thread_id, NULL);
    log_debug(logger, "Hilo del Planificador de Mediano Plazo finalizado");
}

// ==================== FUNCIÓN PRINCIPAL ====================

int start_kernel_scheduler(t_log *logger, t_kernel_config *kernel_config,
                           char *initial_pseudocode_file, int initial_process_size)
{
    log_debug(logger, "Iniciando sistema de planificación del Kernel...");

    // 1. Inicializar semáforos del kernel
    if (initialize_kernel_semaphores(logger) != EXIT_SUCCESS)
    {
        return EXIT_FAILURE;
    }

    // 2. Inicializar estructuras globales: colas de estado y mutexes
    initialize_state_queues_and_mutexes(logger);
    log_debug(logger, "Colas de estado y mutexes inicializados");

    // 3. Crear procesos iniciales
    if (create_initial_processes(logger, kernel_config, initial_pseudocode_file, initial_process_size) != EXIT_SUCCESS)
    {
        cleanup_kernel_resources(logger);
        return EXIT_FAILURE;
    }

    // 4. Configurar argumentos para los hilos planificadores
    configure_scheduler_args(logger, kernel_config);

    // 5. Iniciar planificadores
    if (start_long_term_scheduler(logger) != EXIT_SUCCESS)
    {
        cleanup_kernel_resources(logger);
        return EXIT_FAILURE;
    }

    if (start_short_term_scheduler(logger) != EXIT_SUCCESS)
    {
        cleanup_kernel_resources(logger);
        return EXIT_FAILURE;
    }

    if (start_medium_term_scheduler(logger) != EXIT_SUCCESS)
    {
        cleanup_kernel_resources(logger);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Todos los hilos planificadores iniciados correctamente");

    // 6. TODO: Iniciar servidores para conexiones CPU e IO
    // start_kernel_servers(logger, kernel_config);

    // 7. Esperar finalización de planificadores
    wait_for_schedulers_completion(logger);

    // 8. Liberar recursos al finalizar
    cleanup_kernel_resources(logger);

    log_debug(logger, "Sistema de planificación del Kernel finalizado exitosamente");
    return EXIT_SUCCESS;
}