#include "Include/start_kernel.h"

// #include "Include/Planificadores/state_management.h" // Para inicializar colas y mutexes

// Variables globales para los hilos y sus argumentos
pthread_t lts_thread_id, sts_thread_id, mts_thread_id;
lts_args_t lts_args;
sts_args_t sts_args;
mts_args_t mts_args;

sem_t sem_lts_start_signal;           // Semáforo para la señal del Enter
sem_t global_sem_lts_trigger;         // Semáforo para activar el LTS ante nuevos procesos o liberación de memoria
bool kernel_main_loop_running = true; // Flag para controlar los bucles de los hilos

// Prototipo de la función que contendrá el bucle principal del Kernel post-inicialización
// void kernel_main_loop(t_log *logger, t_kernel_config *kernel_config);

int start_kernel_scheduler(t_log *logger, t_kernel_config *kernel_config, char *initial_pseudocode_file, int initial_process_size)
{

    // 1. Inicializar semáforo para la señal del LTS (Enter)
    if (sem_init(&sem_lts_start_signal, 0, 0) != 0) // Inicializado a 0 (bloqueado)
    {
        log_error(logger, "Error al inicializar sem_lts_start_signal");
        return EXIT_FAILURE;
    }
    log_debug(logger, "Semáforo de inicio para LTS (sem_lts_start_signal) inicializado.");

    // Inicializar semáforo de activación del LTS
    if (sem_init(&global_sem_lts_trigger, 0, 0) != 0) // Inicializado a 0 (LTS espera en él)
    {
        log_error(logger, "Error al inicializar global_sem_lts_trigger");
        sem_destroy(&sem_lts_start_signal);
        return EXIT_FAILURE;
    }
    log_debug(logger, "Semáforo de activación para LTS (global_sem_lts_trigger) inicializado.");

    // 2. Inicializar estructuras globales: Colas de estado y sus mutexes
    initialize_state_queues_and_mutexes(logger);
    log_debug(logger, "Colas de estado y mutexes inicializados.");

    // 3. Crear el primer proceso (proceso inicial)
    t_pcb *initial_process = create_pcb(0, initial_pseudocode_file, initial_process_size, kernel_config, logger);
    t_pcb *initial_process1 = create_pcb(1, initial_pseudocode_file, initial_process_size, kernel_config, logger);
    t_pcb *initial_process2 = create_pcb(2, initial_pseudocode_file, initial_process_size, kernel_config, logger);

    if (initial_process == NULL)
    {
        log_debug(logger, "No se pudo crear el proceso inicial.");
        sem_destroy(&sem_lts_start_signal);
        sem_destroy(&global_sem_lts_trigger); // Destruir también el nuevo semáforo
        destroy_state_queues_and_mutexes(logger);
        return EXIT_FAILURE;
    }
    log_debug(logger, "Proceso inicial (PID %d) creado con archivo: %s, tamaño: %d", initial_process->pid, initial_process->pseudocode_file, initial_process->size);

    // Encolar el proceso inicial en NEW

    log_debug(logger, "Proceso inicial (PID %d) encolado en NEW y LTS notificado.");

    // 4. Configurar argumentos para los hilos planificadores
    lts_args.logger = logger;
    lts_args.kernel_config = kernel_config;
    lts_args.sem_lts_can_start = &sem_lts_start_signal;
    lts_args.kernel_running_flag = &kernel_main_loop_running;

    sts_args.logger = logger;
    sts_args.kernel_config = kernel_config;
    sts_args.kernel_running_flag = &kernel_main_loop_running;
    // TODO: sts_args.ready_queue = READY_queue; (y demás colas, mutexes, semáforos que necesite)

    mts_args.logger = logger;
    mts_args.kernel_config = kernel_config;
    mts_args.kernel_running_flag = &kernel_main_loop_running;
    // TODO: mts_args.blocked_queue = BLOCKED_queue; (y demás colas, mutexes, semáforos que necesite)

    log_debug(logger, "Argumentos para hilos planificadores configurados.");

    // 5. Levantar hilos para los planificadores
    log_debug(logger, "Iniciando hilo del Planificador de Largo Plazo...");
    if (pthread_create(&lts_thread_id, NULL, long_term_scheduler_loop, &lts_args) != 0)
    {
        log_debug(logger, "Error al crear el hilo del Planificador de Largo Plazo.");
        destroy_pcb(initial_process, logger); // Liberar PCB inicial
        destroy_state_queues_and_mutexes(logger);
        sem_destroy(&sem_lts_start_signal);
        sem_destroy(&global_sem_lts_trigger); // Destruir también el nuevo semáforo
        return EXIT_FAILURE;
    }

    log_info(logger, "Presione Enter para iniciar la planificación de Largo Plazo...");
    getchar();                       // Espera el Enter del usuario
    sem_post(&sem_lts_start_signal); // Envía la señal al LTS para que comience
    log_info(logger, "Señal enviada para iniciar el Planificador de Largo Plazo.");

    // log_debug(logger, "Iniciando hilo del Planificador de Corto Plazo...");
    // if (pthread_create(&sts_thread_id, NULL, short_term_scheduler_loop, &sts_args) != 0)
    // {
    //     log_debug(logger, "Error al crear el hilo del Planificador de Corto Plazo.");
    //     kernel_main_loop_running = false; // Indicar a LTS que termine
    //     sem_post(&sem_lts_start_signal);  // Desbloquear LTS para que pueda salir limpiamente
    //     pthread_join(lts_thread_id, NULL);
    //     destroy_pcb(initial_process, logger);
    //     destroy_state_queues_and_mutexes(logger);
    //     sem_destroy(&sem_lts_start_signal);
    //     sem_destroy(&global_sem_lts_trigger); // Destruir también el nuevo semáforo
    //     return EXIT_FAILURE;
    // }

    // log_debug(logger, "Iniciando hilo del Planificador de Mediano Plazo...");
    // if (pthread_create(&mts_thread_id, NULL, medium_term_scheduler_loop, &mts_args) != 0)
    // {
    //     log_debug(logger, "Error al crear el hilo del Planificador de Mediano Plazo.");
    //     kernel_main_loop_running = false; // Indicar a LTS y STS que terminen
    //     sem_post(&sem_lts_start_signal);  // Desbloquear LTS
    //     // Aquí también necesitarías una forma de desbloquear STS si está esperando en un semáforo
    //     pthread_join(lts_thread_id, NULL);
    //     pthread_join(sts_thread_id, NULL);
    //     destroy_pcb(initial_process, logger);
    //     destroy_state_queues_and_mutexes(logger);
    //     sem_destroy(&sem_lts_start_signal);
    //     sem_destroy(&global_sem_lts_trigger); // Destruir también el nuevo semáforo
    //     return EXIT_FAILURE;
    // }

    log_debug(logger, "Todos los hilos planificadores iniciados.");

    // 7. Iniciar servidores para escuchar conexiones de CPU e IO
    // Esta función debería ser bloqueante o manejar sus propios hilos internos.
    // start_kernel_servers(logger, kernel_config);
    // Por ahora, para seguir con la lógica de los planificadores, la comentamos
    // y simulamos un bucle principal o simplemente esperamos a los hilos.

    log_debug(logger, "Kernel listo. Esperando finalización de planificadores...");

    // 8. Esperar a que los hilos planificadores terminen (join)
    // Esto sucederá cuando el Kernel decida apagarse (por ejemplo, por una señal o comando)
    pthread_join(lts_thread_id, NULL);
    log_debug(logger, "Hilo del Planificador de Largo Plazo finalizado.");
    pthread_join(sts_thread_id, NULL);
    log_debug(logger, "Hilo del Planificador de Corto Plazo finalizado.");
    pthread_join(mts_thread_id, NULL);
    log_debug(logger, "Hilo del Planificador de Mediano Plazo finalizado.");

    // 9. Liberar recursos al finalizar
    log_debug(logger, "Finalizando Kernel y liberando recursos...");
    // El PCB inicial ya debería haber sido liberado por el planificador al llegar a EXIT.
    // Si no, asegurarse de que todos los PCBs en todas las colas se liberen.
    destroy_state_queues_and_mutexes(logger); // Esta función debería encargarse de vaciar colas y liberar PCBs.
    sem_destroy(&sem_lts_start_signal);       // Destruir el semáforo de inicio
    sem_destroy(&global_sem_lts_trigger);     // Destruir el semáforo de activación del LTS
    log_debug(logger, "Recursos liberados. Kernel finalizado.");

    return EXIT_SUCCESS;
}

// Implementaciones placeholder para las funciones de los hilos planificadores
// Estas deberían estar en sus respectivos archivos .c
// void* long_term_scheduler_loop(void* args) {
//     lts_args_t* actual_args = (lts_args_t*)args;
//     log_info(actual_args->logger, "LTS: Hilo iniciado.");
//     // Bucle principal del LTS
//     // while(condicion_para_seguir_ejecutando_kernel)
//     // sleep(1); // Simular trabajo
//     log_info(actual_args->logger, "LTS: Hilo finalizando.");
//     return NULL;
// }

// void* short_term_scheduler_loop(void* args) {
//     sts_args_t* actual_args = (sts_args_t*)args;
//     log_info(actual_args->logger, "STS: Hilo iniciado.");
//     // Bucle principal del STS
//     // sleep(1); // Simular trabajo
//     log_info(actual_args->logger, "STS: Hilo finalizando.");
//     return NULL;
// }

// void* medium_term_scheduler_loop(void* args) {
//     mts_args_t* actual_args = (mts_args_t*)args;
//     log_info(actual_args->logger, "MTS: Hilo iniciado.");
//     // Bucle principal del MTS
//     // sleep(1); // Simular trabajo
//     log_info(actual_args->logger, "MTS: Hilo finalizando.");
//     return NULL;
// }

// Nota: Las funciones initialize_state_queues_and_mutexes, add_to_new_queue,
// destroy_pcb y destroy_state_queues_and_mutexes deben estar implementadas
// en kernel_structure.c o state_management.c y sus prototipos en los .h correspondientes.
