#include "../Include/state_managment.h"

// Colas de estado (estáticas para este módulo)
static t_queue *NEW_queue; // Renombrado para evitar conflicto con el enum t_process_state
static t_queue *READY_queue;
static t_queue *EXEC_queue; // Asumo que también tendrás estas
static t_queue *BLOCKED_queue;
static t_queue *SUSP_READY_queue;
static t_queue *SUSP_BLOCKED_queue;
static t_queue *EXIT_queue;

// Lista de pcbs 

static t_list *pcbs_list; // Lista para almacenar todos los PCBs creados


// Semáforo para el grado de multiprogramación
static sem_t sem_ready_process_count;        // Semáforo para contar procesos en READY (STS)
static sem_t sem_new_process_count;          // Semáforo para contar procesos en NEW (LTS)
static sem_t sem_blocked_process_count;      // Semáforo para contar procesos en BLOCKED (MTS)
static sem_t sem_exec_process_count;         // Semáforo para contar procesos en EXEC (STS)
static sem_t sem_exit_process_count;         // Semáforo para contar procesos en EXIT (STS)
static sem_t sem_susp_ready_process_count;   // Semáforo para contar procesos en SUSP_READY (MTS)
static sem_t sem_susp_blocked_process_count; // Semáforo para contar procesos en SUSP_BLOCKED (MTS)

static sem_t sem_pcb_count;


// Mutexes para cada cola de estado
pthread_mutex_t mutex_new;
pthread_mutex_t mutex_ready;
pthread_mutex_t mutex_exec;
pthread_mutex_t mutex_blocked;
pthread_mutex_t mutex_susp_ready;
pthread_mutex_t mutex_susp_blocked;
pthread_mutex_t mutex_exit;

pthread_mutex_t mutex_pcb_list; // Mutex para la lista de PCBs

static sem_t sem_lts_trigger; // Semáforo para activar el LTS
static sem_t sem_sts_trigger;

static sem_t process_ended;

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

// Manejo de la lista de pcbs 

void add_to_pcb_list(t_pcb *pcb){
    pthread_mutex_lock(&mutex_pcb_list);
    list_add(pcbs_list, pcb);
    pthread_mutex_unlock(&mutex_pcb_list);
}


// Agregar un PCB a la cola NEW
// lock
void add_to_new_queue(t_pcb *pcb, t_log *logger)
{ //--------------------------------------------------------------------------------
    pthread_mutex_lock(&mutex_new);
    queue_push(NEW_queue, pcb);
    pthread_mutex_unlock(&mutex_new);
    log_info(logger, "PID: %d agregado a la cola NEW.", pcb->pid);
    sem_post(&sem_lts_trigger);
    sem_post(&sem_new_process_count); // Incrementar el semáforo de procesos en NEW
}
// UNlock

// Obtener y remover un PCB de la cola NEW (FIFO)
t_pcb *pop_from_new_queue()
{ //-----------------------------------------------------------------------------------------------
    t_pcb *pcb = NULL;

    if (!queue_is_empty(NEW_queue))
    {
        pcb = queue_pop(NEW_queue);
    }

    return pcb;
}

// Agregar un PCB a la cola READY
void add_to_ready_queue(t_pcb *pcb)
{

    queue_push(READY_queue, pcb);
    sem_post(&sem_ready_process_count); // Incrementar el semáforo de procesos en READY
    trigger_sts_post();

    // Aquí podrías señalar a un semáforo si el Planificador de Corto Plazo está esperando
}

// Obtener y remover un PCB de la cola READY (FIFO)
t_pcb *pop_from_ready_queue()
{
    t_pcb *pcb = NULL;

    if (!queue_is_empty(READY_queue))
    {
        pcb = queue_pop(READY_queue);
        sem_wait(&sem_ready_process_count);
    }

    return pcb;
}

t_pcb *peek_from_ready_queue()
{
    t_pcb *pcb = NULL;

    if (!queue_is_empty(READY_queue))
    {
        pcb = queue_peek(READY_queue);
    }

    return pcb;
}

t_pcb *peek_from_new_queue()
{
    t_pcb *pcb = NULL;
    if (!queue_is_empty(NEW_queue))
    {
        pcb = queue_peek(NEW_queue);
    }
    return pcb;
}

t_pcb *peek_smallest_process_from_new_queue()
{
    t_pcb *smaller_pcb = NULL;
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
    return smaller_pcb;
}

t_pcb *pop_smallest_process_from_new_queue()
{
    t_pcb *smaller_pcb = NULL;
    int smaller_pcb_index = -1;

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
    return smaller_pcb;
}

bool new_is_empty()
{
    bool is_empty = false;
    is_empty = queue_is_empty(NEW_queue);
    return is_empty;
}

bool is_ready_queue_empty()
{
    bool is_empty = false;
    is_empty = queue_is_empty(READY_queue);
    return is_empty;
}

bool susp_ready_is_empty()
{
    bool is_empty = false;
    is_empty = queue_is_empty(SUSP_READY_queue);
    return is_empty;
}

void trigger_lts_wait()
{
    sem_wait(&sem_lts_trigger);
}

void trigger_sts_wait()
{
    sem_wait(&sem_sts_trigger);
}

void trigger_lts_post()
{
    sem_post(&sem_lts_trigger);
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
