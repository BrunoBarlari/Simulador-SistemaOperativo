#include "../Include/state_managment.h"

// Colas de estado (estáticas para este módulo)
static t_queue *NEW_queue; // Renombrado para evitar conflicto con el enum t_process_state
static t_queue *READY_queue;
static t_queue *EXEC_queue; // Asumo que también tendrás estas
static t_queue *BLOCKED_queue;
static t_queue *SUSP_READY_queue;
static t_queue *SUSP_BLOCKED_queue;
static t_queue *EXIT_queue;

// Semáforo para el grado de multiprogramación
static sem_t *sem_ready_process_count; // Semáforo para contar procesos en READY (STS)
static sem_t *sem_new_process_count;   // Semáforo para contar procesos en NEW (LTS)
static sem_t *sem_blocked_process_count;      // Semáforo para contar procesos en BLOCKED (MTS)
static sem_t *sem_exec_process_count;         // Semáforo para contar procesos en EXEC (STS)
static sem_t *sem_exit_process_count;         // Semáforo para contar procesos en EXIT (STS)
static sem_t *sem_susp_ready_process_count;   // Semáforo para contar procesos en SUSP_READY (MTS)
static sem_t *sem_susp_blocked_process_count; // Semáforo para contar procesos en SUSP_BLOCKED (MTS)

// Mutexes para cada cola de estado
pthread_mutex_t mutex_new;
pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_blocked;
pthread_mutex_t mutex_susp_ready;
pthread_mutex_t mutex_susp_blocked;
pthread_mutex_t mutex_exit;


sem_t *sem_lts_trigger; // Semáforo para activar el LTS

// --- Inicialización de las colas y mutexes ---
// Esta función debería llamarse una vez al iniciar el Kernel
void initialize_state_queues_and_mutexes(t_log *logger)
{
    NEW_queue = queue_create();
    READY_queue = queue_create();
    EXEC_queue = queue_create();
    BLOCKED_queue = queue_create();
    SUSP_READY_queue = queue_create();
    SUSP_BLOCKED_queue = queue_create();
    EXIT_queue = queue_create();

    if (pthread_mutex_init(&mutex_new, NULL) != 0)
    {
        perror("Error inicializando mutex_new");
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_ready, NULL) != 0)
    {
        perror("Error inicializando mutex_ready");
        // Aquí deberías destruir los mutexes ya inicializados antes de salir
        pthread_mutex_destroy(&mutex_new);
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_exec, NULL) != 0)
    {
        perror("Error inicializando mutex_exec");
        // ... destruir mutexes anteriores ...
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_blocked, NULL) != 0)
    {
        perror("Error inicializando mutex_blocked");
        // ... destruir mutexes anteriores ...
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_susp_ready, NULL) != 0)
    {
        perror("Error inicializando mutex_susp_ready");
        // ... destruir mutexes anteriores ...
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_susp_blocked, NULL) != 0)
    {
        perror("Error inicializando mutex_susp_blocked");
        // ... destruir mutexes anteriores ...
        exit(EXIT_FAILURE);
    }
    if (pthread_mutex_init(&mutex_exit, NULL) != 0)
    {
        perror("Error inicializando mutex_exit");
        // ... destruir mutexes anteriores ...
        exit(EXIT_FAILURE);
    }
    // Loggear éxito si es necesario
    log_debug(logger, "Semaforos y listas creados correctamente");
}

// --- Funciones para manipular las colas (ejemplos) ---

// Agregar un PCB a la cola NEW
// lock
void add_to_new_queue(t_pcb *pcb, t_log *logger, sem_t *sem_lts_trigger)
{ //--------------------------------------------------------------------------------
    pthread_mutex_lock(&mutex_new);
    queue_push(NEW_queue, pcb);
    pthread_mutex_unlock(&mutex_new);
    log_info(logger, "PID: %d agregado a la cola NEW.", pcb->pid);
    if (sem_lts_trigger != NULL)
    {
        log_info(logger, "Notificando al LTS (sem_post a sem_lts_trigger) que hay un nuevo proceso.");
        sem_post(sem_lts_trigger);
    }
    else
    {
        log_warning(logger, "sem_lts_trigger es NULL en add_to_new_queue. No se puede notificar al LTS.");
    }
}
// UNlock

// Obtener y remover un PCB de la cola NEW (FIFO)
t_pcb *pop_from_new_queue()
{ //-----------------------------------------------------------------------------------------------
    t_pcb *pcb = NULL;
    pthread_mutex_lock(&mutex_new);
    if (!queue_is_empty(NEW_queue))
    {
        pcb = queue_pop(NEW_queue);
    }
    pthread_mutex_unlock(&mutex_new);
    return pcb;
}

// Agregar un PCB a la cola READY
void add_to_ready_queue(t_pcb *pcb)
{
    pthread_mutex_lock(&mutex_ready);
    queue_push(READY_queue, pcb);
    sem_post(sem_ready_process_count); // Incrementar el semáforo de procesos en READY
    pthread_mutex_unlock(&mutex_ready);
    // Aquí podrías señalar a un semáforo si el Planificador de Corto Plazo está esperando
}

// Obtener y remover un PCB de la cola READY (FIFO)
t_pcb *pop_from_ready_queue()
{
    t_pcb *pcb = NULL;
    pthread_mutex_lock(&mutex_ready);
    if (!queue_is_empty(READY_queue))
    {
        pcb = queue_pop(READY_queue);
        sem_wait(sem_ready_process_count);
    }
    pthread_mutex_unlock(&mutex_ready);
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

t_pcb *new_is_empty()
{
    bool is_empty = false;
    pthread_mutex_lock(&mutex_new);
    is_empty = queue_is_empty(NEW_queue);
    pthread_mutex_unlock(&mutex_new);
    return is_empty;
}

void trigger_wait()
{
    sem_wait(sem_lts_trigger);
}

void trigger_post()
{
    sem_post(sem_lts_trigger);
}

// ... Implementar funciones similares para las otras colas (EXEC, BLOCKED, etc.) ...
// Por ejemplo, para EXEC, usualmente solo hay un proceso, así que podría no ser una cola,
// sino una variable simple protegida por mutex_exec.
// t_pcb* current_exec_pcb = NULL;
//
// void set_exec_pcb(t_pcb* pcb) {
//     pthread_mutex_lock(&mutex_exec);
//     current_exec_pcb = pcb;
//     pthread_mutex_unlock(&mutex_exec);
// }
//
// t_pcb* get_exec_pcb() {
//     pthread_mutex_lock(&mutex_exec);
//     t_pcb* pcb = current_exec_pcb;
//     pthread_mutex_unlock(&mutex_exec);
//     return pcb;
// }
//
// void clear_exec_pcb() {
//     pthread_mutex_lock(&mutex_exec);
//     current_exec_pcb = NULL;
//     pthread_mutex_unlock(&mutex_exec);
// }

// --- Destrucción de las colas y mutexes ---
// Esta función debería llamarse una vez al finalizar el Kernel
void destroy_state_queues_and_mutexes(t_log *logger)
{
    // Primero, asegurarse de que las colas estén vacías y los PCBs gestionados
    // (liberados o movidos a EXIT y luego liberados)
    // Aquí solo se destruyen las estructuras de las colas y los mutexes.
    // La liberación de los PCBs dentro de las colas debe manejarse
    // como parte de la finalización de procesos.

    // pthread_mutex_lock(&mutex_new);
    // queue_destroy_and_destroy_elements(NEW_queue, (void*)destroy_pcb_internal); // Asumiendo que tienes una función para liberar PCBs
    // pthread_mutex_unlock(&mutex_new); // Aunque después de destroy, el lock es más por formalidad
    // pthread_mutex_destroy(&mutex_new);

    // pthread_mutex_lock(&mutex_ready);
    // queue_destroy_and_destroy_elements(READY_queue, (void*)destroy_pcb_internal);
    // pthread_mutex_unlock(&mutex_ready);
    // pthread_mutex_destroy(&mutex_ready);

    // pthread_mutex_lock(&mutex_exec);
    // // Si EXEC es solo un puntero, liberar ese PCB si existe
    // // if (current_exec_pcb != NULL) destroy_pcb_internal(current_exec_pcb);
    // queue_destroy_and_destroy_elements(EXEC_queue, (void*)destroy_pcb_internal); // Si EXEC es una cola
    // pthread_mutex_unlock(&mutex_exec);
    // pthread_mutex_destroy(&mutex_exec);

    // pthread_mutex_lock(&mutex_blocked);
    // queue_destroy_and_destroy_elements(BLOCKED_queue, (void*)destroy_pcb_internal);
    // pthread_mutex_unlock(&mutex_blocked);
    // pthread_mutex_destroy(&mutex_blocked);

    // pthread_mutex_lock(&mutex_susp_ready);
    // queue_destroy_and_destroy_elements(SUSP_READY_queue, (void*)destroy_pcb_internal);
    // pthread_mutex_unlock(&mutex_susp_ready);
    // pthread_mutex_destroy(&mutex_susp_ready);

    // pthread_mutex_lock(&mutex_susp_blocked);
    // queue_destroy_and_destroy_elements(SUSP_BLOCKED_queue, (void*)destroy_pcb_internal);
    // pthread_mutex_unlock(&mutex_susp_blocked);
    // pthread_mutex_destroy(&mutex_susp_blocked);

    // pthread_mutex_lock(&mutex_exit);
    // queue_destroy_and_destroy_elements(EXIT_queue, (void*)destroy_pcb_internal);
    // pthread_mutex_unlock(&mutex_exit);
    // pthread_mutex_destroy(&mutex_exit);

    // Loggear éxito si es necesario
    log_debug(logger, "Kernel finalizado correctamente");
}

// Función auxiliar para liberar PCBs (debe estar definida en kernel_structure.c o similar)
// void destroy_pcb_internal(t_pcb* pcb) {
//     // Lógica para liberar la memoria de un PCB
//     // free(pcb->pseudocode_file);
//     // free(pcb);
// }

void mutex_lock_new()
{
    pthread_mutex_lock(&mutex_new);
}

void mutex_unlock_new()
{
    pthread_mutex_unlock(&mutex_new);
}
void mutex_lock_ready()
{
    pthread_mutex_lock(&mutex_ready);
}
void mutex_unlock_ready()
{
    pthread_mutex_unlock(&mutex_ready);
}
void mutex_lock_exec()
{
    pthread_mutex_lock(&mutex_exec);
}
void mutex_unlock_exec()
{
    pthread_mutex_unlock(&mutex_exec);
}
void mutex_lock_blocked()
{
    pthread_mutex_lock(&mutex_blocked);
}
void mutex_unlock_blocked()
{
    pthread_mutex_unlock(&mutex_blocked);
}
void mutex_lock_susp_ready()
{
    pthread_mutex_lock(&mutex_susp_ready);
}
void mutex_unlock_susp_ready()
{
    pthread_mutex_unlock(&mutex_susp_ready);
}
void mutex_lock_susp_blocked()
{
    pthread_mutex_lock(&mutex_susp_blocked);
}
void mutex_unlock_susp_blocked()
{
    pthread_mutex_unlock(&mutex_susp_blocked);
}
void mutex_lock_exit()
{
    pthread_mutex_lock(&mutex_exit);
}
void mutex_unlock_exit()
{
    pthread_mutex_unlock(&mutex_exit);
}
