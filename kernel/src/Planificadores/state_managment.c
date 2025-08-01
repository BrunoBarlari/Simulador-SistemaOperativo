#include "../Include/state_managment.h"

// ================================================================================
// VARIABLES GLOBALES ESTÁTICAS
// ================================================================================

// Colas de estado
static t_queue *NEW_queue;
static t_queue *READY_queue;
static t_queue *EXEC_queue;
static t_queue *BLOCKED_queue;
static t_queue *SUSP_READY_queue;
static t_queue *SUSP_BLOCKED_queue;
static t_queue *EXIT_queue;

// Lista de PCBs
static t_list *pcbs_list;

// Semáforos para conteo de procesos por estado
static sem_t sem_new_process_count;
static sem_t sem_ready_process_count;
static sem_t sem_exec_process_count;
static sem_t sem_blocked_process_count;
static sem_t sem_susp_ready_process_count;
static sem_t sem_susp_blocked_process_count;
static sem_t sem_exit_process_count;

// Semáforos de control de planificadores
static sem_t sem_lts_trigger;
static sem_t sem_sts_trigger;
static sem_t sem_ready_queue_updated; // Nuevo semáforo para SRT cuando llega un proceso a READY
static sem_t process_ended;
static sem_t waited_for_mts;

// Variable global para controlar el espacio de memoria disponible
static bool global_memory_space_available;
static sem_t sem_memory_space; // Semáforo para controlar el espacio de memoria disponible
static sem_t sem_memory_free;  // Semáforo para controlar la liberación de memoria

static sem_t free_cpus;

// Semáforo para sincronización de desalojo de CPU en SRT
static sem_t sem_cpu_preemption_completed;

// Mutexes para sincronización de colas
pthread_mutex_t mutex_new;
pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_blocked;
pthread_mutex_t mutex_susp_ready;
pthread_mutex_t mutex_susp_blocked;
pthread_mutex_t mutex_exit;
pthread_mutex_t mutex_pcb_list;

pthread_mutex_t memory_communication;

// ================================================================================
// FUNCIONES DE INICIALIZACIÓN Y DESTRUCCIÓN
// ================================================================================

void initialize_state_queues_and_mutexes(t_log *logger)
{
    // Inicializar colas
    NEW_queue = queue_create();
    READY_queue = queue_create();
    EXEC_queue = queue_create();
    BLOCKED_queue = queue_create();
    SUSP_READY_queue = queue_create();
    SUSP_BLOCKED_queue = queue_create();
    EXIT_queue = queue_create();

    // Inicializar lista de PCBs
    pcbs_list = list_create();

    // Inicializar mutexes
    if (pthread_mutex_init(&mutex_new, NULL) != 0)
    {
        perror("Error inicializando mutex_new");
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_ready, NULL) != 0)
    {
        perror("Error inicializando mutex_ready");
        pthread_mutex_destroy(&mutex_new);
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_exec, NULL) != 0)
    {
        perror("Error inicializando mutex_exec");
        pthread_mutex_destroy(&mutex_new);
        pthread_mutex_destroy(&mutex_ready);
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_blocked, NULL) != 0)
    {
        perror("Error inicializando mutex_blocked");
        pthread_mutex_destroy(&mutex_new);
        pthread_mutex_destroy(&mutex_ready);
        pthread_mutex_destroy(&mutex_exec);
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_susp_ready, NULL) != 0)
    {
        perror("Error inicializando mutex_susp_ready");
        pthread_mutex_destroy(&mutex_new);
        pthread_mutex_destroy(&mutex_ready);
        pthread_mutex_destroy(&mutex_exec);
        pthread_mutex_destroy(&mutex_blocked);
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_susp_blocked, NULL) != 0)
    {
        perror("Error inicializando mutex_susp_blocked");
        pthread_mutex_destroy(&mutex_new);
        pthread_mutex_destroy(&mutex_ready);
        pthread_mutex_destroy(&mutex_exec);
        pthread_mutex_destroy(&mutex_blocked);
        pthread_mutex_destroy(&mutex_susp_ready);
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_exit, NULL) != 0)
    {
        perror("Error inicializando mutex_exit");
        pthread_mutex_destroy(&mutex_new);
        pthread_mutex_destroy(&mutex_ready);
        pthread_mutex_destroy(&mutex_exec);
        pthread_mutex_destroy(&mutex_blocked);
        pthread_mutex_destroy(&mutex_susp_ready);
        pthread_mutex_destroy(&mutex_susp_blocked);
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_pcb_list, NULL) != 0)
    {
        perror("Error inicializando mutex_pcb_list");
        pthread_mutex_destroy(&mutex_new);
        pthread_mutex_destroy(&mutex_ready);
        pthread_mutex_destroy(&mutex_exec);
        pthread_mutex_destroy(&mutex_blocked);
        pthread_mutex_destroy(&mutex_susp_ready);
        pthread_mutex_destroy(&mutex_susp_blocked);
        pthread_mutex_destroy(&mutex_exit);
        exit(EXIT_FAILURE);
    }

    // Inicializar semáforos de conteo
    sem_init(&sem_new_process_count, 0, 0);
    sem_init(&sem_ready_process_count, 0, 0);
    sem_init(&sem_exec_process_count, 0, 0);
    sem_init(&sem_blocked_process_count, 0, 0);
    sem_init(&sem_susp_ready_process_count, 0, 0);
    sem_init(&sem_susp_blocked_process_count, 0, 0);
    sem_init(&sem_exit_process_count, 0, 0);

    // Inicializar semáforos de control
    sem_init(&sem_lts_trigger, 0, 0);
    sem_init(&sem_sts_trigger, 0, 0);
    sem_init(&sem_ready_queue_updated, 0, 0); // Inicializar nuevo semáforo
    sem_init(&process_ended, 0, 0);

    // Inicializar semáforos de control de memoria
    sem_init(&sem_memory_space, 0, 0);
    sem_init(&sem_memory_free, 0, 0);
    sem_init(&free_cpus, 0, 0);

    // Inicializar semáforo de desalojo de CPU
    sem_init(&sem_cpu_preemption_completed, 0, 0);

    log_debug(logger, "Semaforos y listas creados correctamente");
}

void destroy_state_queues_and_mutexes(t_log *logger)
{
    // Destruir semáforos de memoria
    sem_destroy(&sem_memory_space);
    sem_destroy(&sem_memory_free);
    sem_destroy(&free_cpus);

    // Destruir semáforo de desalojo de CPU
    sem_destroy(&sem_cpu_preemption_completed);

    // Destruir semáforos de control
    sem_destroy(&sem_lts_trigger);
    sem_destroy(&sem_sts_trigger);
    sem_destroy(&sem_ready_queue_updated); // Destruir nuevo semáforo
    sem_destroy(&process_ended);

    // Destruir semáforos de conteo
    sem_destroy(&sem_new_process_count);
    sem_destroy(&sem_ready_process_count);
    sem_destroy(&sem_exec_process_count);
    sem_destroy(&sem_blocked_process_count);
    sem_destroy(&sem_susp_ready_process_count);
    sem_destroy(&sem_susp_blocked_process_count);
    sem_destroy(&sem_exit_process_count);

    // Destruir mutexes
    pthread_mutex_destroy(&mutex_new);
    pthread_mutex_destroy(&mutex_ready);
    pthread_mutex_destroy(&mutex_exec);
    pthread_mutex_destroy(&mutex_blocked);
    pthread_mutex_destroy(&mutex_susp_ready);
    pthread_mutex_destroy(&mutex_susp_blocked);
    pthread_mutex_destroy(&mutex_exit);
    pthread_mutex_destroy(&mutex_pcb_list);

    // Destruir colas (liberando memoria)
    if (NEW_queue)
    {
        queue_destroy(NEW_queue);
        NEW_queue = NULL;
    }
    if (READY_queue)
    {
        queue_destroy(READY_queue);
        READY_queue = NULL;
    }
    if (EXEC_queue)
    {
        queue_destroy(EXEC_queue);
        EXEC_queue = NULL;
    }
    if (BLOCKED_queue)
    {
        queue_destroy(BLOCKED_queue);
        BLOCKED_queue = NULL;
    }
    if (SUSP_READY_queue)
    {
        queue_destroy(SUSP_READY_queue);
        SUSP_READY_queue = NULL;
    }
    if (SUSP_BLOCKED_queue)
    {
        queue_destroy(SUSP_BLOCKED_queue);
        SUSP_BLOCKED_queue = NULL;
    }
    if (EXIT_queue)
    {
        queue_destroy(EXIT_queue);
        EXIT_queue = NULL;
    }

    // Destruir lista de PCBs
    if (pcbs_list)
    {
        list_destroy(pcbs_list);
        pcbs_list = NULL;
    }

    log_debug(logger, "Estructuras de estado, semáforos y mutexes destruidos correctamente");
}

// ================================================================================
// FUNCIONES DE TRANSICIÓN DE ESTADO
// ================================================================================

void transition_state(t_pcb *pcb, t_process_state new_state, t_log *logger) // TODO: importante cambiarlo de la lista vieja y agregarlo a la lista del nuevo
{
    if (pcb != NULL && pcb->state != new_state)
    {
        t_process_state old_state = pcb->state;

        // Adquirir mutex según el estado de destino
        switch (new_state)
        {
        case NEW:
            pthread_mutex_lock(&mutex_new);
            break;
        case READY:
            pthread_mutex_lock(&mutex_ready);
            break;
        case EXEC:
            pthread_mutex_lock(&mutex_exec);
            break;
        case BLOCKED:
            pthread_mutex_lock(&mutex_blocked);
            break;
        case SUSP_READY:
            pthread_mutex_lock(&mutex_susp_ready);
            break;
        case SUSP_BLOCKED:
            pthread_mutex_lock(&mutex_susp_blocked);
            break;
        case EXIT:
            pthread_mutex_lock(&mutex_exit);
            break;
        }

        // Actualizar métricas de tiempo ANTES de cambiar el estado
        update_time_metrics(pcb, old_state);

        // Cambiar el estado
        pcb->state = new_state;
        log_info(logger, "Cambio de Estado: “## (%i) Pasa del estado %s al estado %s”",
                 pcb->pid, process_state_to_string(old_state), process_state_to_string(pcb->state));

        // Actualizar contadores de estado DESPUÉS de cambiar el estado
        update_state_metrics(pcb);

        // Liberar mutex según el estado de destino
        switch (new_state)
        {
        case NEW:
            pthread_mutex_unlock(&mutex_new);
            break;
        case READY:
            pthread_mutex_unlock(&mutex_ready);
            break;
        case EXEC:
            pthread_mutex_unlock(&mutex_exec);
            break;
        case BLOCKED:
            pthread_mutex_unlock(&mutex_blocked);
            break;
        case SUSP_READY:
            pthread_mutex_unlock(&mutex_susp_ready);
            break;
        case SUSP_BLOCKED:
            pthread_mutex_unlock(&mutex_susp_blocked);
            break;
        case EXIT:
            pthread_mutex_unlock(&mutex_exit);
            break;
        }
    }
}

// ================================================================================
// FUNCIONES DE MANEJO DE LISTA DE PCBs
// ================================================================================

void add_to_pcb_list(t_pcb *pcb)
{
    pthread_mutex_lock(&mutex_pcb_list);
    list_add(pcbs_list, pcb);
    pthread_mutex_unlock(&mutex_pcb_list);
}

t_pcb *find_process_by_pid(uint32_t pid)
{
    t_pcb *found_pcb = NULL;

    pthread_mutex_lock(&mutex_pcb_list);
    for (int i = 0; i < list_size(pcbs_list); i++)
    {
        t_pcb *pcb = (t_pcb *)list_get(pcbs_list, i);
        if (pcb != NULL && pcb->pid == pid)
        {
            found_pcb = pcb;
            break;
        }
    }
    pthread_mutex_unlock(&mutex_pcb_list);

    return found_pcb;
}

void remove_process_by_pid(uint32_t pid, t_log *logger)
{
    pthread_mutex_lock(&mutex_pcb_list);
    for (int i = 0; i < list_size(pcbs_list); i++)
    {
        t_pcb *pcb = (t_pcb *)list_get(pcbs_list, i);
        if (pcb != NULL && pcb->pid == pid)
        {
            list_remove(pcbs_list, i); // Elimina el elemento de la lista
            destroy_pcb(pcb, logger);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_pcb_list);
}

// ================================================================================
// FUNCIONES DE AGREGAR A COLAS - ORDENADAS POR ESTADO
// ================================================================================

void add_to_new_queue(t_pcb *pcb, t_log *logger)
{

    pthread_mutex_lock(&mutex_new);
    queue_push(NEW_queue, pcb);
    pthread_mutex_unlock(&mutex_new);

    log_debug(logger, "PID: %d agregado a la cola NEW.", pcb->pid);

    sem_post(&sem_new_process_count);
    sem_post(&sem_lts_trigger);
}

void add_to_ready_queue(t_pcb *pcb)
{
    pthread_mutex_lock(&mutex_ready);
    queue_push(READY_queue, pcb);
    pthread_mutex_unlock(&mutex_ready);

    sem_post(&sem_ready_process_count);
    // trigger_sts_post();
}

void add_to_exec_queue(t_pcb *pcb)
{
    pthread_mutex_lock(&mutex_exec);
    queue_push(EXEC_queue, pcb);
    pthread_mutex_unlock(&mutex_exec);

    sem_post(&sem_exec_process_count);
}

void add_to_blocked_queue(t_pcb *pcb)
{
    pthread_mutex_lock(&mutex_blocked);
    queue_push(BLOCKED_queue, pcb);
    pthread_mutex_unlock(&mutex_blocked);

    sem_post(&sem_blocked_process_count);

    // Notificar al MTS que un proceso entró a BLOCKED
    mts_notify_process_blocked(pcb->pid);
}

void add_to_susp_ready_queue(t_pcb *pcb)
{
    pthread_mutex_lock(&mutex_susp_ready);
    queue_push(SUSP_READY_queue, pcb);
    pthread_mutex_unlock(&mutex_susp_ready);

    sem_post(&sem_susp_ready_process_count);
    sem_post(&sem_lts_trigger);
}

void add_to_susp_blocked_queue(t_pcb *pcb)
{
    pthread_mutex_lock(&mutex_susp_blocked);
    queue_push(SUSP_BLOCKED_queue, pcb);
    pthread_mutex_unlock(&mutex_susp_blocked);

    sem_post(&sem_susp_blocked_process_count);
}

void add_to_exit_queue(t_pcb *pcb, t_log *logger)
{
    uint32_t answer;

    pthread_mutex_lock(&mutex_exit);
    queue_push(EXIT_queue, pcb);
    pthread_mutex_unlock(&mutex_exit);

    sem_post(&sem_exit_process_count);

    int socket = create_mem_socket(logger);

    serialize_pid(EXIT_INSTRUCTION, pcb->pid, socket);

    if (recv(socket, &answer, sizeof(uint32_t), 0) == 0)
    {
        log_error(logger, "Error al recibir respuesta de Memoria al liberar PID %d", pcb->pid);
    }
    else
    {
        log_info(logger, "## (%i) - Finaliza el proceso", pcb->pid);
        print_pcb_metrics(pcb, logger);
        remove_process_by_pid(pcb->pid, logger); // Corrected to use pcb->pid
        trigger_lts_post();
        post_sem_memory_space();
        post_sem_memory_free();
    }
    close(socket);
}

t_pcb *remove_from_new_queue_by_pid(int pid)
{
    pthread_mutex_lock(&mutex_new);

    t_pcb *pcb = NULL;
    for (int i = 0; i < list_size(NEW_queue->elements); i++)
    {
        t_pcb *current = list_get(NEW_queue->elements, i);
        if (current->pid == pid)
        {
            pcb = list_remove(NEW_queue->elements, i);
            break;
        }
    }

    pthread_mutex_unlock(&mutex_new);

    if (pcb != NULL)
        sem_wait(&sem_new_process_count);

    return pcb;
}

t_pcb *remove_from_ready_queue_by_pid(int pid)
{
    pthread_mutex_lock(&mutex_ready);
    t_pcb *pcb = NULL;
    for (int i = 0; i < list_size(READY_queue->elements); i++)
    {
        t_pcb *current = list_get(READY_queue->elements, i);
        if (current->pid == pid)
        {
            pcb = list_remove(READY_queue->elements, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_ready);

    if (pcb != NULL)
        sem_wait(&sem_ready_process_count);

    return pcb;
}

t_pcb *remove_from_exec_queue_by_pid(int pid)
{
    pthread_mutex_lock(&mutex_exec);
    t_pcb *pcb = NULL;
    for (int i = 0; i < list_size(EXEC_queue->elements); i++)
    {
        t_pcb *current = list_get(EXEC_queue->elements, i);
        if (current->pid == pid)
        {
            pcb = list_remove(EXEC_queue->elements, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_exec);

    if (pcb != NULL)
        sem_wait(&sem_exec_process_count);

    return pcb;
}

t_pcb *remove_from_blocked_queue_by_pid(int pid)
{
    pthread_mutex_lock(&mutex_blocked);
    t_pcb *pcb = NULL;
    for (int i = 0; i < list_size(BLOCKED_queue->elements); i++)
    {
        t_pcb *current = list_get(BLOCKED_queue->elements, i);
        if (current->pid == pid)
        {
            pcb = list_remove(BLOCKED_queue->elements, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_blocked);

    mts_cancel_suspension_timer(pid);

    if (pcb != NULL)
        sem_wait(&sem_blocked_process_count);

    return pcb;
}

t_pcb *remove_from_susp_ready_queue_by_pid(int pid)
{
    pthread_mutex_lock(&mutex_susp_ready);
    t_pcb *pcb = NULL;
    for (int i = 0; i < list_size(SUSP_READY_queue->elements); i++)
    {
        t_pcb *current = list_get(SUSP_READY_queue->elements, i);
        if (current->pid == pid)
        {
            pcb = list_remove(SUSP_READY_queue->elements, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_susp_ready);

    if (pcb != NULL)
        sem_wait(&sem_susp_ready_process_count);

    return pcb;
}

t_pcb *remove_from_susp_blocked_queue_by_pid(int pid)
{
    pthread_mutex_lock(&mutex_susp_blocked);
    t_pcb *pcb = NULL;
    for (int i = 0; i < list_size(SUSP_BLOCKED_queue->elements); i++)
    {
        t_pcb *current = list_get(SUSP_BLOCKED_queue->elements, i);
        if (current->pid == pid)
        {
            pcb = list_remove(SUSP_BLOCKED_queue->elements, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_susp_blocked);

    if (pcb != NULL)
        sem_wait(&sem_susp_blocked_process_count);

    return pcb;
}

t_pcb *remove_from_exit_queue_by_pid(int pid)
{
    pthread_mutex_lock(&mutex_exit);
    t_pcb *pcb = NULL;
    for (int i = 0; i < list_size(EXIT_queue->elements); i++)
    {
        t_pcb *current = list_get(EXIT_queue->elements, i);
        if (current->pid == pid)
        {
            pcb = list_remove(EXIT_queue->elements, i);
            break;
        }
    }
    pthread_mutex_unlock(&mutex_exit);

    if (pcb != NULL)
        sem_wait(&sem_exit_process_count);

    return pcb;
}

// ================================================================================
// FUNCIONES DE POP (EXTRAER) DE COLAS - ORDENADAS POR ESTADO
// ================================================================================

t_pcb *pop_from_new_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_new);
    if (!queue_is_empty(NEW_queue))
    {
        pcb = queue_pop(NEW_queue);
    }
    pthread_mutex_unlock(&mutex_new);

    return pcb;
}

t_pcb *pop_from_ready_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_ready);
    if (!queue_is_empty(READY_queue))
    {
        pcb = queue_pop(READY_queue);
        pthread_mutex_unlock(&mutex_ready);
        sem_wait(&sem_ready_process_count);
        return pcb;
    }
    pthread_mutex_unlock(&mutex_ready);

    return pcb;
}

t_pcb *pop_from_exec_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_exec);
    if (!queue_is_empty(EXEC_queue))
    {
        pcb = queue_pop(EXEC_queue);
        pthread_mutex_unlock(&mutex_exec);
        sem_wait(&sem_exec_process_count);
        return pcb;
    }
    pthread_mutex_unlock(&mutex_exec);

    return pcb;
}

t_pcb *pop_from_blocked_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_blocked);
    if (!queue_is_empty(BLOCKED_queue))
    {
        pcb = queue_pop(BLOCKED_queue);
        pthread_mutex_unlock(&mutex_blocked);
        sem_wait(&sem_blocked_process_count);
        return pcb;
    }
    pthread_mutex_unlock(&mutex_blocked);

    return pcb;
}

t_pcb *pop_from_susp_ready_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_susp_ready);
    if (!queue_is_empty(SUSP_READY_queue))
    {
        pcb = queue_pop(SUSP_READY_queue);
        pthread_mutex_unlock(&mutex_susp_ready);
        sem_wait(&sem_susp_ready_process_count);
        return pcb;
    }
    pthread_mutex_unlock(&mutex_susp_ready);

    return pcb;
}

t_pcb *pop_from_susp_blocked_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_susp_blocked);
    if (!queue_is_empty(SUSP_BLOCKED_queue))
    {
        pcb = queue_pop(SUSP_BLOCKED_queue);
        pthread_mutex_unlock(&mutex_susp_blocked);
        sem_wait(&sem_susp_blocked_process_count);
        return pcb;
    }
    pthread_mutex_unlock(&mutex_susp_blocked);

    return pcb;
}

t_pcb *pop_from_exit_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_exit);
    if (!queue_is_empty(EXIT_queue))
    {
        pcb = queue_pop(EXIT_queue);
        pthread_mutex_unlock(&mutex_exit);
        sem_wait(&sem_exit_process_count);
        return pcb;
    }
    pthread_mutex_unlock(&mutex_exit);

    return pcb;
}

// ================================================================================
// FUNCIONES DE PEEK (OBSERVAR SIN EXTRAER) DE COLAS - ORDENADAS POR ESTADO
// ================================================================================

t_pcb *peek_from_new_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_new);
    if (!queue_is_empty(NEW_queue))
    {
        pcb = queue_peek(NEW_queue);
    }
    pthread_mutex_unlock(&mutex_new);

    return pcb;
}

t_pcb *peek_from_ready_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_ready);
    if (!queue_is_empty(READY_queue))
    {
        pcb = queue_peek(READY_queue);
    }
    pthread_mutex_unlock(&mutex_ready);

    return pcb;
}

t_pcb *peek_from_susp_ready_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_susp_ready);
    if (!queue_is_empty(SUSP_READY_queue))
    {
        pcb = queue_peek(SUSP_READY_queue);
    }
    pthread_mutex_unlock(&mutex_susp_ready);

    return pcb;
}

t_pcb *peek_from_exec_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_exec);
    if (!queue_is_empty(EXEC_queue))
    {
        pcb = queue_peek(EXEC_queue);
    }
    pthread_mutex_unlock(&mutex_exec);

    return pcb;
}

t_pcb *peek_from_blocked_queue()
{
    t_pcb *pcb = NULL;

    pthread_mutex_lock(&mutex_blocked);
    if (!queue_is_empty(BLOCKED_queue))
    {
        pcb = queue_peek(BLOCKED_queue);
    }
    pthread_mutex_unlock(&mutex_blocked);

    return pcb;
}

// ================================================================================
// FUNCIONES DE SELECCIÓN POR TAMAÑO - ALGORITMO DE MENOR PROCESO
// ================================================================================

t_pcb *peek_smallest_process_from_new_queue()
{
    t_pcb *smaller_pcb = NULL;

    pthread_mutex_lock(&mutex_new);
    if (!queue_is_empty(NEW_queue))
    {
        t_list *new_list = NEW_queue->elements;
        if (!list_is_empty(new_list))
        {
            smaller_pcb = (t_pcb *)list_get(new_list, 0);
            for (int i = 1; i < list_size(new_list); i++)
            {
                t_pcb *current_pcb = (t_pcb *)list_get(new_list, i);
                if (current_pcb->size < smaller_pcb->size)
                {
                    smaller_pcb = current_pcb;
                }
            }
        }
    }
    pthread_mutex_unlock(&mutex_new);

    return smaller_pcb;
}

t_pcb *peek_smallest_process_from_susp_ready_queue()
{
    t_pcb *smaller_pcb = NULL;

    pthread_mutex_lock(&mutex_susp_ready);
    if (!queue_is_empty(SUSP_READY_queue))
    {
        t_list *susp_ready_list = SUSP_READY_queue->elements;
        if (!list_is_empty(susp_ready_list))
        {
            smaller_pcb = (t_pcb *)list_get(susp_ready_list, 0);
            for (int i = 1; i < list_size(susp_ready_list); i++)
            {
                t_pcb *current_pcb = (t_pcb *)list_get(susp_ready_list, i);
                if (current_pcb->size < smaller_pcb->size)
                {
                    smaller_pcb = current_pcb;
                }
            }
        }
    }
    pthread_mutex_unlock(&mutex_susp_ready);

    return smaller_pcb;
}

t_pcb *peek_smallest_process_from_ready_queue()
{
    t_pcb *smaller_pcb = NULL;

    pthread_mutex_lock(&mutex_ready);
    if (!queue_is_empty(READY_queue))
    {
        t_list *ready_list = READY_queue->elements;
        if (!list_is_empty(ready_list))
        {
            smaller_pcb = (t_pcb *)list_get(ready_list, 0);
            for (int i = 1; i < list_size(ready_list); i++)
            {
                t_pcb *current_pcb = (t_pcb *)list_get(ready_list, i);
                if (current_pcb->size < smaller_pcb->size)
                {
                    smaller_pcb = current_pcb;
                }
            }
        }
    }
    pthread_mutex_unlock(&mutex_ready);

    return smaller_pcb;
}

t_pcb *pop_smallest_process_from_new_queue()
{
    t_pcb *smaller_pcb = NULL;
    int smaller_pcb_index = -1;

    pthread_mutex_lock(&mutex_new);
    if (!queue_is_empty(NEW_queue))
    {
        t_list *new_list = NEW_queue->elements;
        if (!list_is_empty(new_list))
        {
            smaller_pcb_index = 0;
            t_pcb *current_smallest = (t_pcb *)list_get(new_list, 0);

            for (int i = 1; i < list_size(new_list); i++)
            {
                t_pcb *current_pcb = (t_pcb *)list_get(new_list, i);
                if (current_pcb->size < current_smallest->size)
                {
                    current_smallest = current_pcb;
                    smaller_pcb_index = i;
                }
            }
            smaller_pcb = list_remove(new_list, smaller_pcb_index);
        }
    }
    pthread_mutex_unlock(&mutex_new);

    if (smaller_pcb != NULL)
    {
        sem_wait(&sem_new_process_count);
    }

    return smaller_pcb;
}

t_pcb *pop_smallest_process_from_ready_queue()
{
    t_pcb *smaller_pcb = NULL;
    int smaller_pcb_index = -1;

    pthread_mutex_lock(&mutex_ready);
    if (!queue_is_empty(READY_queue))
    {
        t_list *ready_list = READY_queue->elements;
        if (!list_is_empty(ready_list))
        {
            smaller_pcb_index = 0;
            t_pcb *current_smallest = (t_pcb *)list_get(ready_list, 0);

            for (int i = 1; i < list_size(ready_list); i++)
            {
                t_pcb *current_pcb = (t_pcb *)list_get(ready_list, i);
                if (current_pcb->size < current_smallest->size)
                {
                    current_smallest = current_pcb;
                    smaller_pcb_index = i;
                }
            }
            smaller_pcb = list_remove(ready_list, smaller_pcb_index);
        }
    }
    pthread_mutex_unlock(&mutex_ready);

    if (smaller_pcb != NULL)
    {
        sem_wait(&sem_ready_process_count);
    }

    return smaller_pcb;
}

t_pcb *pop_smallest_process_from_susp_ready_queue()
{
    t_pcb *smaller_pcb = NULL;
    int smaller_pcb_index = -1;

    pthread_mutex_lock(&mutex_susp_ready);
    if (!queue_is_empty(SUSP_READY_queue))
    {
        t_list *susp_ready_list = SUSP_READY_queue->elements;
        if (!list_is_empty(susp_ready_list))
        {
            smaller_pcb_index = 0;
            t_pcb *current_smallest = (t_pcb *)list_get(susp_ready_list, 0);

            for (int i = 1; i < list_size(susp_ready_list); i++)
            {
                t_pcb *current_pcb = (t_pcb *)list_get(susp_ready_list, i);
                if (current_pcb->size < current_smallest->size)
                {
                    current_smallest = current_pcb;
                    smaller_pcb_index = i;
                }
            }
            smaller_pcb = list_remove(susp_ready_list, smaller_pcb_index);
        }
    }
    pthread_mutex_unlock(&mutex_susp_ready);

    if (smaller_pcb != NULL)
    {
        sem_wait(&sem_susp_ready_process_count);
    }

    return smaller_pcb;
}

/**
 * @brief Extrae el proceso con menor tiempo de CPU estimado de la cola READY
 *
 * Esta función busca en la cola READY el proceso con el menor tiempo de CPU
 * estimado (estimated_burst) y lo extrae de la cola. Es utilizada por los
 * algoritmos SJF y SRT para seleccionar el proceso con menor tiempo de ejecución.
 *
 * @return t_pcb* Proceso con menor tiempo estimado, NULL si la cola está vacía
 *
 * @note Thread-safe mediante mutex de protección
 * @note Actualiza el semáforo de conteo de procesos en READY
 */
t_pcb *pop_smallest_cpu_time_from_ready_queue()
{
    t_pcb *smallest_pcb = NULL;
    int smallest_pcb_index = -1;

    pthread_mutex_lock(&mutex_ready);
    if (!queue_is_empty(READY_queue))
    {
        t_list *ready_list = READY_queue->elements;
        if (!list_is_empty(ready_list))
        {
            smallest_pcb_index = 0;
            t_pcb *current_smallest = (t_pcb *)list_get(ready_list, 0);

            for (int i = 1; i < list_size(ready_list); i++)
            {
                t_pcb *current_pcb = (t_pcb *)list_get(ready_list, i);
                if (current_pcb->estimated_burst < current_smallest->estimated_burst)
                {
                    current_smallest = current_pcb;
                    smallest_pcb_index = i;
                }
            }
            smallest_pcb = list_remove(ready_list, smallest_pcb_index);
        }
    }
    pthread_mutex_unlock(&mutex_ready);

    if (smallest_pcb != NULL)
    {
        sem_wait(&sem_ready_process_count);
    }

    return smallest_pcb;
}

t_pcb *peek_smallest_cpu_time_from_ready_queue()
{
    t_pcb *smallest_pcb = NULL;

    pthread_mutex_lock(&mutex_ready);
    if (!queue_is_empty(READY_queue))
    {
        t_list *ready_list = READY_queue->elements;
        if (!list_is_empty(ready_list))
        {
            smallest_pcb = (t_pcb *)list_get(ready_list, 0);

            for (int i = 1; i < list_size(ready_list); i++)
            {
                t_pcb *current_pcb = (t_pcb *)list_get(ready_list, i);
                if (current_pcb->estimated_burst < smallest_pcb->estimated_burst)
                {
                    smallest_pcb = current_pcb;
                }
            }
        }
    }
    pthread_mutex_unlock(&mutex_ready);

    return smallest_pcb;
}

void print_ready_queue_pids()
{
    pthread_mutex_lock(&mutex_ready);

    if (queue_is_empty(READY_queue))
    {
        printf("READY queue is empty.\n");
    }
    else
    {
        t_list *ready_list = READY_queue->elements;
        printf("PIDs en READY queue: [");

        for (int i = 0; i < list_size(ready_list); i++)
        {
            t_pcb *pcb = (t_pcb *)list_get(ready_list, i);
            printf("%d", pcb->pid);
            if (i < list_size(ready_list) - 1)
                printf(", ");
        }

        printf("]\n");
    }

    pthread_mutex_unlock(&mutex_ready);
}


// ================================================================================
// FUNCIONES DE VERIFICACIÓN DE ESTADO VACÍO - ORDENADAS POR ESTADO
// ================================================================================

bool new_is_empty()
{
    bool is_empty;
    pthread_mutex_lock(&mutex_new);
    is_empty = queue_is_empty(NEW_queue);
    pthread_mutex_unlock(&mutex_new);
    return is_empty;
}

bool is_ready_queue_empty()
{
    bool is_empty;
    pthread_mutex_lock(&mutex_ready);
    is_empty = queue_is_empty(READY_queue);
    pthread_mutex_unlock(&mutex_ready);
    return is_empty;
}

bool exec_is_empty()
{
    bool is_empty;
    pthread_mutex_lock(&mutex_exec);
    is_empty = queue_is_empty(EXEC_queue);
    pthread_mutex_unlock(&mutex_exec);
    return is_empty;
}

bool blocked_is_empty()
{
    bool is_empty;
    pthread_mutex_lock(&mutex_blocked);
    is_empty = queue_is_empty(BLOCKED_queue);
    pthread_mutex_unlock(&mutex_blocked);
    return is_empty;
}

bool susp_ready_is_empty()
{
    bool is_empty;
    pthread_mutex_lock(&mutex_susp_ready);
    is_empty = queue_is_empty(SUSP_READY_queue);
    pthread_mutex_unlock(&mutex_susp_ready);
    return is_empty;
}

bool susp_blocked_is_empty()
{
    bool is_empty;
    pthread_mutex_lock(&mutex_susp_blocked);
    is_empty = queue_is_empty(SUSP_BLOCKED_queue);
    pthread_mutex_unlock(&mutex_susp_blocked);
    return is_empty;
}

bool exit_is_empty()
{
    bool is_empty;
    pthread_mutex_lock(&mutex_exit);
    is_empty = queue_is_empty(EXIT_queue);
    pthread_mutex_unlock(&mutex_exit);
    return is_empty;
}

// ================================================================================
// FUNCIONES DE CONTROL DE PLANIFICADORES
// ================================================================================

void trigger_lts_wait()
{
    sem_wait(&sem_lts_trigger);
}

void trigger_lts_post()
{
    sem_post(&sem_lts_trigger);
}

void post_waited_for_mts()
{
    sem_post(&waited_for_mts);
}

void wait_waited_for_mts()
{
    sem_wait(&waited_for_mts);
}

void trigger_sts_wait()
{
    sem_wait(&sem_sts_trigger);
}

void trigger_sts_post()
{
    sem_post(&sem_sts_trigger);
}

void trigger_process_ended_wait()
{
    sem_wait(&process_ended);
}

void trigger_process_ended_post()
{
    sem_post(&process_ended);
}

void memory_mutex_lock()
{
    pthread_mutex_lock(&memory_communication);
}

void memory_mutex_unlock()
{
    pthread_mutex_unlock(&memory_communication);
}

// ================================================================================
// FUNCIONES DE CONTROL DE READY QUEUE PARA SRT
// ================================================================================

void wait_ready_queue_updated()
{
    sem_wait(&sem_ready_queue_updated);
}

void post_ready_queue_updated()
{
    sem_post(&sem_ready_queue_updated);
}

void print_ready_queue_updated_value()
{
    int value;
    if (sem_getvalue(&sem_sts_trigger, &value) == 0)
    {
        printf("Valor actual de sts_sem:s %d\n", value);
    }
    else
    {
        perror("Error al obtener el valor del semáforo");
    }
}

// ================================================================================
// FUNCIONES DE CONTROl DE ESPACIO DE MEMORIA
// ================================================================================

void post_sem_memory_space()
{
    sem_post(&sem_memory_space);
}

void wait_sem_memory_space()
{
    sem_wait(&sem_memory_space);
}

void wait_sem_memory_free()
{
    sem_wait(&sem_memory_free);
}

// free_cpus

void wait_free_cpus()
{
    sem_wait(&free_cpus);
}

void post_free_cpus()
{
    sem_post(&free_cpus);
}

void post_sem_memory_free()
{
    sem_post(&sem_memory_free);
}

void set_global_memory_space(bool space_available)
{
    global_memory_space_available = space_available;
}

bool get_global_memory_space()
{
    return global_memory_space_available;
}

// ================================================================================
// FUNCIONES DE CONTROL DE DESALOJO DE CPU
// ================================================================================

void wait_cpu_preemption_completed()
{
    sem_wait(&sem_cpu_preemption_completed);
}

void post_cpu_preemption_completed()
{
    sem_post(&sem_cpu_preemption_completed);
}

/**
 * @brief Calcula la diferencia en nanosegundos entre dos timespec
 *
 * Esta función calcula la diferencia de tiempo entre dos struct timespec
 * y retorna el resultado en nanosegundos como uint32_t. Es utilizada para
 * calcular el tiempo real de CPU que utilizó un proceso.
 *
 * @param start Tiempo de inicio
 * @param end Tiempo de finalización
 * @return uint32_t Diferencia en nanosegundos
 *
 * @note Si end es menor que start, retorna 0
 * @note Maneja correctamente el overflow de nanosegundos
 */
uint32_t resta_timespec_ms_u32(struct timespec *start, struct timespec *end)
{
    if (end->tv_sec < start->tv_sec ||
        (end->tv_sec == start->tv_sec && end->tv_nsec < start->tv_nsec))
    {
        return 0; // Tiempo negativo, retornar 0
    }

    long diff_sec = end->tv_sec - start->tv_sec;
    long diff_nsec = end->tv_nsec - start->tv_nsec;

    if (diff_nsec < 0)
    {
        diff_sec--;
        diff_nsec += 1000000000L;
    }

    uint64_t total_ms = ((uint64_t)diff_sec * 1000) + (diff_nsec / 1000000);

    if (total_ms > UINT32_MAX)
    {
        return UINT32_MAX;
    }

    return (uint32_t)total_ms;
}

// void log_sem(t_log logger){

// }