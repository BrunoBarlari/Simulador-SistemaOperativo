#include "../Include/Planificadores/medium_term_scheduler.h"

// ================================================================================
// VARIABLES GLOBALES PARA EL MTS
// ================================================================================

// Control de inicialización del MTS
static bool mts_initialized = false;
static t_log *mts_logger = NULL;
static t_kernel_config *mts_config = NULL;
static volatile bool *mts_kernel_running_flag = NULL;

// ================================================================================
// FUNCIONES DE INICIALIZACIÓN
// ================================================================================

/**
 * @brief Inicializa el sistema MTS con la configuración necesaria
 * @param logger Logger para tracking
 * @param config Configuración del kernel
 * @param kernel_running_flag Flag de ejecución del kernel
 * @return 0 en éxito, -1 en error
 */
int initialize_mts_system(t_log *logger, t_kernel_config *config, volatile bool *kernel_running_flag)
{
    if (mts_initialized)
    {
        log_debug(logger, "MTS: Sistema ya inicializado");
        return 0;
    }

    mts_logger = logger;
    mts_config = config;
    mts_kernel_running_flag = kernel_running_flag;
    mts_initialized = true;

    log_debug(logger, "MTS: Sistema inicializado correctamente");
    log_debug(logger, "MTS: Tiempo de suspensión configurado: %s ms", config->TIEMPO_SUSPENSION);
    return 0;
}

/**
 * @brief Finaliza el sistema MTS
 */
void finalize_mts_system(void)
{
    if (mts_initialized)
    {
        mts_initialized = false;
        mts_logger = NULL;
        mts_config = NULL;
        mts_kernel_running_flag = NULL;
    }
}

// ================================================================================
// FUNCIONES AUXILIARES PRIVADAS
// ================================================================================

/**
 * @brief Cancela el timer de suspensión de un proceso
 * @param pid PID del proceso
 * @param logger Logger para tracking
 */
static void cancel_suspension_timer(uint32_t pid, t_log *logger)
{
    t_pcb *process = find_process_by_pid(pid);
    if (!process)
    {
        log_debug(logger, "MTS: No se encontró proceso PID: %d para cancelar timer", pid);
        return;
    }

    if (process->suspension_timer_active==1)
    {
        // Marcar el timer como inactivo
        process->suspension_timer_active = 0;
        process->suspension_timer_accepted = 0;
        post_waited_for_mts();

        // El hilo se cancelará automáticamente al verificar el flag
        log_debug(logger, "MTS: Timer de suspensión cancelado para proceso PID: %d", pid);
    }
}

/**
 * @brief Suspende un proceso moviéndolo de BLOCKED a SUSP_BLOCKED
 * @param pid PID del proceso a suspender
 * @param logger Logger para tracking
 * @return true si se suspendió correctamente, false en caso contrario
 */
static bool suspend_process_to_swap(t_pcb * process, t_log *logger)
{
    
    if (!process)
    {
        log_error(logger, "MTS: No se encontró el proceso PID: %d para suspender", process->pid);
        return false;
    }

    // Verificar que el proceso esté en estado BLOCKED

    if (process->state != BLOCKED)
    {
        log_debug(logger, "MTS: Proceso PID: %d no está en BLOCKED (estado: %s). No se suspende.",
                  process->pid, process_state_to_string(process->state));
        return false;
    }
    process->suspension_timer_accepted = 1;

    log_debug(logger, "MTS: Suspendiendo proceso PID: %d (BLOCKED -> SUSP_BLOCKED)", process->pid);

    // Comunicar con memoria para mover el proceso a SWAP
    serialize_ask_for_space2(process->pid, 1, get_mem_socket_mts());
    
    printf("LE MANDO EL PROCESO %i EFECTIVAMENTE A MEMORIA al socket: %i\n",process->pid,get_mem_socket_mts());
    
    // Esperar respuesta de memoria
    uint32_t response = 1;
    if (recv(get_mem_socket_mts(), &response, sizeof(uint32_t), 0) == 0) 
    {
       log_error(logger, "MTS: Error al recibir respuesta de memoria para suspensión PID: %d", process->pid);
       
       return false;
    }
    
    process->suspension_timer_accepted = 0;
    printf("RECIBO EL MENSAJE PARA SUSPENDER A %i y la respuesta es %i\n",process->pid,response);

    if (response == 0)
    { // Asumiendo que 1 = éxito
        printf("MEMORIA FALLA AL SUSPENDER EL PROCESO %i \n", process->pid);
        log_error(logger, "MTS: Memoria falló al suspender proceso PID: %d", process->pid);
        return false;
    }
    

    // Cambiar estado del proceso
    transition_state(process, SUSP_BLOCKED, logger);

    remove_from_blocked_queue_by_pid(process->pid);
    add_to_susp_blocked_queue(process);

    // Desactivar el timer de suspensión
    process->suspension_timer_active = 0;
    post_waited_for_mts();

    log_debug(logger, "MTS: Proceso PID: %d suspendido exitosamente", process->pid);

    // Liberar memoria - activar LTS para posible admisión de procesos
    trigger_lts_post();
    post_sem_memory_space();
    post_sem_memory_free();
    

    return true;
}

// ================================================================================
// FUNCIONES PÚBLICAS PARA INTEGRACIÓN
// ================================================================================

/**
 * @brief Función principal para iniciar timer de suspensión de un proceso específico
 * @param pid PID del proceso que entró a BLOCKED
 *
 * Esta es la función que debes llamar cuando un proceso se mete a la lista de bloqueados.
 * Arranca un timer por el tiempo configurado en TIEMPO_SUSPENSION y hace un usleep.
 * Una vez finalizado ese tiempo checkea si el proceso sigue en estado BLOCKED y lo pasa
 * a SUSP_BLOCKED. Si el proceso ya no se encuentra en BLOCKED, mata el hilo.
 *
 * Checkeos que se realizan:
 * - Verifica que el MTS esté inicializado
 * - Verifica que el proceso exista
 * - Verifica que el proceso no tenga ya un timer activo
 * - Verifica que el kernel siga ejecutándose
 * - Verifica que el proceso siga en BLOCKED al finalizar el timer
 *
 * @note Se levanta un hilo independiente por cada proceso que llama a esta función
 * @note Es thread-safe y puede ser llamada desde cualquier contexto
 */
void start_suspension_timer_for_process(uint32_t pid)
{
    if (!mts_initialized)
    {
        return;
    }

    t_pcb *process = find_process_by_pid(pid);
    if (!process)
    {
        log_debug(mts_logger, "MTS: No se encontró proceso PID: %d para iniciar timer", pid);
        return;
    }

    // Verificar si el proceso ya tiene un timer activo
    if (process->suspension_timer_active==1)
    {
        log_debug(mts_logger, "MTS: Proceso PID: %d ya tiene timer de suspensión activo", pid);
        return;
    }

    // Verificar que el proceso esté en BLOCKED
    if (process->state != BLOCKED)
    {
        log_debug(mts_logger, "MTS: Proceso PID: %d no está en BLOCKED. No se inicia timer", pid);
        return;
    }

    uint32_t suspension_time = atoi(mts_config->TIEMPO_SUSPENSION);

    // Crear argumentos para el timer
    suspension_timer_args_t *timer_args = malloc(sizeof(suspension_timer_args_t));
    if (!timer_args)
    {
        log_error(mts_logger, "MTS: Error al alocar memoria para timer del proceso PID: %d", pid);
        return;
    }

    timer_args->pid = pid;
    timer_args->suspension_time_ms = suspension_time;
    timer_args->logger = mts_logger;
    timer_args->kernel_running_flag = mts_kernel_running_flag;

    // Crear el hilo del timer
    pthread_t timer_thread;
    printf("SE LEVANTA UN HILO PARA EL PROCESO: %i \n", pid);
    process->suspension_timer_active = 1;
    process->suspension_timer_accepted = 0;
    
    if (pthread_create(&timer_thread, NULL, suspension_timer_thread, timer_args) != 0)
    {
        log_error(mts_logger, "MTS: Error al crear hilo de timer para proceso PID: %d", pid);
        free(timer_args);
        return;
    }
    process->suspension_timer = timer_thread;
    // Marcar el timer como activo y guardar el ID del hilo
    // Detach del hilo para limpieza automática
    pthread_detach(timer_thread);

    log_debug(mts_logger, "MTS: Timer de suspensión iniciado para proceso PID: %d (%d ms)",
              pid, suspension_time);
}

/**
 * @brief Función para ser llamada cuando un proceso entra a BLOCKED (wrapper)
 * @param pid PID del proceso que entró a BLOCKED
 *
 * Esta función es un wrapper que mantiene compatibilidad con la implementación anterior.
 * Internamente llama a start_suspension_timer_for_process().
 */
void mts_notify_process_blocked(uint32_t pid)
{
    printf("EL PROCESO %i NOTIFICA QUE ENTRÓ A LA COLA DE BLOCKEADO \n", pid);
    start_suspension_timer_for_process(pid);
}

/**
 * @brief Función para cancelar el timer cuando un proceso sale de BLOCKED
 * @param pid PID del proceso que salió de BLOCKED
 *
 * Esta función debe ser llamada cuando un proceso sale del estado BLOCKED
 * (por ejemplo, cuando termina su I/O) para cancelar su timer de suspensión.
 */
void mts_cancel_suspension_timer(uint32_t pid)
{
    if (!mts_initialized)
    {
        return;
    }

    cancel_suspension_timer(pid, mts_logger);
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

    // Convertir milisegundos a microsegundos para usleep

    t_pcb *process = find_process_by_pid(pid);

    int blocked_count_before = process->ME.blocked_count;

    // Esperar el tiempo de suspensión
    usleep(suspension_time_ms*1000);

    int blocked_count_after = process->ME.blocked_count;

    if(blocked_count_after > blocked_count_before){
        process->suspension_timer_active = 0;
        return NULL;
    }

    printf("SE HACEN LOS CHECKEOS PARA EL PROCESO %i \n", pid);

    // Verificar si el kernel sigue ejecutándose
    if (!(*kernel_running_flag))
    {
        log_debug(logger, "MTS: Timer cancelado por finalización del kernel (PID: %d)", pid);
        free(timer_args);
        return NULL;
    }

    // Verificar si el proceso aún existe

    if (!process)
    {
        log_debug(logger, "MTS: Proceso PID: %d no existe al finalizar timer", pid);
        free(timer_args);
        return NULL;
    }

    // Verificar si el timer sigue activo (no fue cancelado)
    // if (process->suspension_timer_active==0)
    // {
    //     log_debug(logger, "MTS: Timer para proceso PID: %d fue cancelado", pid);
    //     free(timer_args);
    //     return NULL;
    // }

    // Verificar si el proceso sigue en BLOCKED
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
    printf("SE ENVIA EL PROCESO %i A SUSPENDER\n", pid);
    suspend_process_to_swap(process, logger);

    free(timer_args);
    return NULL;
}

// ================================================================================
// FUNCIÓN PRINCIPAL DEL PLANIFICADOR DE MEDIANO PLAZO (MANTENIDA PARA COMPATIBILIDAD)
// ================================================================================

void *medium_term_scheduler_loop(void *args)
{
    mts_args_t *mts_args = (mts_args_t *)args;
    t_log *logger = mts_args->logger;
    t_kernel_config *config = mts_args->kernel_config;
    volatile bool *kernel_running_flag = mts_args->kernel_running_flag;

    // Inicializar el sistema MTS
    if (initialize_mts_system(logger, config, kernel_running_flag) != 0)
    {
        log_error(logger, "MTS: Error al inicializar sistema MTS. Finalizando.");
        return NULL;
    }

    log_debug(logger, "MTS: Planificador de Mediano Plazo iniciado");

    // El bucle principal ya no es necesario porque cada proceso maneja su propio timer
    // Mantenemos este hilo vivo solo para compatibilidad
     while (*kernel_running_flag)
    {
        sleep(1); // Dormir por 1 segundo y verificar si el kernel sigue corriendo
    }

    log_debug(logger, "MTS: Planificador de Mediano Plazo finalizando");

    // Limpiar recursos
    finalize_mts_system();

    return NULL;
}