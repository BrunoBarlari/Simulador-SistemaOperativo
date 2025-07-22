#include "../Include/Planificadores/medium_term_scheduler.h"

// ================================================================================
// VARIABLES GLOBALES PARA EL MTS
// ================================================================================

// Semáforo para activar el MTS cuando un proceso entra a BLOCKED
static sem_t sem_mts_trigger;
static bool mts_initialized = false;

// ================================================================================
// FUNCIONES DE INICIALIZACIÓN
// ================================================================================

/**
 * @brief Inicializa el semáforo del MTS
 * @param logger Logger para tracking
 * @return 0 en éxito, -1 en error
 */
static int initialize_mts_semaphore(t_log *logger)
{
    if (sem_init(&sem_mts_trigger, 0, 0) != 0)
    {
        log_error(logger, "MTS: Error al inicializar sem_mts_trigger");
        return -1;
    }
    mts_initialized = true;
    log_debug(logger, "MTS: Semáforo inicializado correctamente");
    return 0;
}

/**
 * @brief Destruye el semáforo del MTS
 */
static void destroy_mts_semaphore(void)
{
    if (mts_initialized)
    {
        sem_destroy(&sem_mts_trigger);
        mts_initialized = false;
    }
}

// ================================================================================
// FUNCIONES AUXILIARES PRIVADAS
// ================================================================================

/**
 * @brief Inicia un timer de suspensión para un proceso específico
 * @param pid PID del proceso a monitorear
 * @param suspension_time_ms Tiempo de suspensión en milisegundos
 * @param logger Logger para tracking
 * @param kernel_running_flag Flag de ejecución del kernel
 * @return 0 en éxito, -1 en error
 */
static int start_suspension_timer(uint32_t pid, uint32_t suspension_time_ms,
                                  t_log *logger, volatile bool *kernel_running_flag)
{
    t_pcb *process = find_process_by_pid(pid);
    if (!process)
    {
        log_error(logger, "MTS: No se encontró el proceso PID: %d para iniciar timer", pid);
        return -1;
    }

    // Verificar si el proceso ya tiene un timer activo
    if (process->suspension_timer_active)
    {
        log_debug(logger, "MTS: Proceso PID: %d ya tiene timer de suspensión activo", pid);
        return 0;
    }

    // Crear argumentos para el timer
    suspension_timer_args_t *timer_args = malloc(sizeof(suspension_timer_args_t));
    if (!timer_args)
    {
        log_error(logger, "MTS: Error al alocar memoria para timer del proceso PID: %d", pid);
        return -1;
    }

    timer_args->pid = pid;
    timer_args->suspension_time_ms = suspension_time_ms;
    timer_args->logger = logger;
    timer_args->kernel_running_flag = kernel_running_flag;

    // Crear el hilo del timer
    pthread_t timer_thread;
    if (pthread_create(&timer_thread, NULL, suspension_timer_thread, timer_args) != 0)
    {
        log_error(logger, "MTS: Error al crear hilo de timer para proceso PID: %d", pid);
        free(timer_args);
        return -1;
    }

    // Marcar el timer como activo y guardar el ID del hilo
    process->suspension_timer_active = 1;
    process->suspension_timer = timer_thread;

    // Detach del hilo para limpieza automática
    pthread_detach(timer_thread);

    log_debug(logger, "MTS: Timer de suspensión iniciado para proceso PID: %d (%d ms)",
              pid, suspension_time_ms);
    return 0;
}

/**
 * @brief Suspende un proceso moviéndolo de BLOCKED a SUSP_BLOCKED
 * @param pid PID del proceso a suspender
 * @param logger Logger para tracking
 * @return true si se suspendió correctamente, false en caso contrario
 */
static bool suspend_process_to_swap(uint32_t pid, t_log *logger)
{
    t_pcb *process = find_process_by_pid(pid);
    if (!process)
    {
        log_error(logger, "MTS: No se encontró el proceso PID: %d para suspender", pid);
        return false;
    }

    // Verificar que el proceso esté en estado BLOCKED
    if (process->state != BLOCKED)
    {
        log_debug(logger, "MTS: Proceso PID: %d no está en BLOCKED (estado: %s). No se suspende.",
                  pid, process_state_to_string(process->state));
        return false;
    }

    log_debug(logger, "MTS: Suspendiendo proceso PID: %d (BLOCKED -> SUSP_BLOCKED)", pid);

    // Comunicar con memoria para mover el proceso a SWAP
    memory_mutex_lock();
    serialize_pid(SUSP_PROCESS, pid, get_mem_socket());
    memory_mutex_unlock();

    // Esperar respuesta de memoria
    uint32_t response;
    memory_mutex_lock();
    if (recv(get_mem_socket(), &response, sizeof(uint32_t), 0) == 0)
    {
        memory_mutex_unlock();
        log_error(logger, "MTS: Error al recibir respuesta de memoria para suspensión PID: %d", pid);
        return false;
    }
    memory_mutex_unlock();
    if (response == 0)
    { // Asumiendo que 1 = éxito
        log_error(logger, "MTS: Memoria falló al suspender proceso PID: %d", pid);
        return false;
    }

    // Cambiar estado del proceso
    transition_state(process, SUSP_BLOCKED, logger);
    remove_from_blocked_queue_by_pid(pid);
    add_to_susp_blocked_queue(process);

    // Desactivar el timer de suspensión
    process->suspension_timer_active = 0;

    log_debug(logger, "MTS: Proceso PID: %d suspendido exitosamente", pid);

    // Liberar memoria - activar LTS para posible admisión de procesos
   
    trigger_lts_post();
    post_sem_memory_space();
    post_sem_memory_free();

    return true;
}

/**
 * @brief Procesa todos los procesos en BLOCKED para iniciar timers
 * @param logger Logger para tracking
 * @param config Configuración del kernel
 * @param kernel_running_flag Flag de ejecución del kernel
 */
static void process_blocked_queue_for_timers(t_log *logger, t_kernel_config *config,
                                             volatile bool *kernel_running_flag)
{
    if (blocked_is_empty())
    {
        log_debug(logger, "MTS: Cola BLOCKED vacía, no hay procesos para procesar");
        return;
    }

    uint32_t suspension_time = atoi(config->TIEMPO_SUSPENSION);

    // Obtener una copia segura del proceso para evitar use-after-free
    t_pcb *process = peek_from_blocked_queue();

    // Verificar que el proceso aún existe y es válido antes de acceder a sus campos
    if (!process)
    {
        log_debug(logger, "MTS: No hay procesos válidos en la cola BLOCKED");
        return;
    }

    // Verificar que el proceso sigue en estado BLOCKED antes de procesar
    if (process->state != BLOCKED)
    {
        log_debug(logger, "MTS: Proceso ya no está en BLOCKED, omitiendo");
        return;
    }

    // Solo procesar si no tiene timer activo
    if (!process->suspension_timer_active)
    {
        log_debug(logger, "MTS: Iniciando timer para proceso PID: %d", process->pid);
        start_suspension_timer(process->pid, suspension_time, logger, kernel_running_flag);
    }
}

// ================================================================================
// FUNCIONES PÚBLICAS PARA INTEGRACIÓN
// ================================================================================

/**
 * @brief Función para ser llamada cuando un proceso entra a BLOCKED
 * @param pid PID del proceso que entró a BLOCKED
 * @param logger Logger para tracking
 */
void mts_notify_process_blocked(uint32_t pid)
{
    if (!mts_initialized)
    {
        return;
    }

    // Activar el MTS para procesar este proceso
    sem_post(&sem_mts_trigger);
}

// ================================================================================
// FUNCIÓN DEL TIMER DE SUSPENSIÓN
// ================================================================================

void *suspension_timer_thread(void *args)
{
    suspension_timer_args_t *timer_args = (suspension_timer_args_t *)args;
    uint32_t pid = timer_args->pid;
    uint32_t suspension_time_ms = timer_args->suspension_time_ms;
    t_log *logger = timer_args->logger;
    volatile bool *kernel_running_flag = timer_args->kernel_running_flag;

    log_debug(logger, "MTS: Timer iniciado para proceso PID: %d (%d ms)", pid, suspension_time_ms);

    // Esperar el tiempo de suspensión
    usleep(suspension_time_ms); // usleep toma microsegundos

    // Verificar si el kernel sigue ejecutándose
    if (!(*kernel_running_flag))
    {
        log_debug(logger, "MTS: Timer cancelado por finalización del kernel (PID: %d)", pid);
        free(timer_args);
        return NULL;
    }

    // Verificar si el proceso aún existe y está en BLOCKED
    t_pcb *process = find_process_by_pid(pid);
    if (!process)
    {
        log_debug(logger, "MTS: Proceso PID: %d no existe al finalizar timer", pid);
        free(timer_args);
        return NULL;
    }

    if (process->state != BLOCKED)
    {
        log_debug(logger, "MTS: Proceso PID: %d ya no está en BLOCKED al finalizar timer (estado: %s)",
                  pid, process_state_to_string(process->state));
        process->suspension_timer_active = 0;
        free(timer_args);
        return NULL;
    }

    // Suspender el proceso
    log_debug(logger, "MTS: Timeout alcanzado para proceso PID: %d. Iniciando suspensión...", pid);
    suspend_process_to_swap(pid, logger);

    free(timer_args);
    return NULL;
}

// ================================================================================
// FUNCIÓN PRINCIPAL DEL PLANIFICADOR DE MEDIANO PLAZO
// ================================================================================

void *medium_term_scheduler_loop(void *args)
{
    mts_args_t *mts_args = (mts_args_t *)args;
    t_log *logger = mts_args->logger;
    t_kernel_config *config = mts_args->kernel_config;
    volatile bool *kernel_running_flag = mts_args->kernel_running_flag;

    // Inicializar semáforo del MTS
    if (initialize_mts_semaphore(logger) != 0)
    {
        log_error(logger, "MTS: Error al inicializar semáforos. Finalizando.");
        return NULL;
    }

    log_debug(logger, "MTS: Planificador de Mediano Plazo iniciado");
    log_debug(logger, "MTS: Tiempo de suspensión configurado: %s ms", config->TIEMPO_SUSPENSION);

    // Bucle principal del MTS
    while (*kernel_running_flag)
    {
        // Esperar activación del MTS
        sem_wait(&sem_mts_trigger);

        // Verificar si el kernel sigue ejecutándose
        if (!(*kernel_running_flag))
        {
            log_debug(logger, "MTS: Señal de finalización recibida");
            break;
        }

        log_debug(logger, "MTS: Activación recibida. Procesando procesos en BLOCKED...");

        // Procesar procesos bloqueados para iniciar timers de suspensión
        process_blocked_queue_for_timers(logger, config, kernel_running_flag);
    }

    log_debug(logger, "MTS: Planificador de Mediano Plazo finalizando");

    // Limpiar recursos
    destroy_mts_semaphore();

    return NULL;
}