#ifndef STATE_MANAGEMENT_H
#define STATE_MANAGEMENT_H

#include "../Include/process_structure.h"
#include <commons/collections/queue.h>
#include <commons/log.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

// ================================================================================
// FUNCIONES DE INICIALIZACIÓN Y DESTRUCCIÓN
// ================================================================================
void initialize_state_queues_and_mutexes(t_log *logger);
void destroy_state_queues_and_mutexes(t_log *logger);

// ================================================================================
// FUNCIONES DE TRANSICIÓN DE ESTADO
// ================================================================================
void transition_state(t_pcb *pcb, t_process_state new_state, t_log *logger);

// ================================================================================
// FUNCIONES DE MANEJO DE LISTA DE PCBs
// ================================================================================
void add_to_pcb_list(t_pcb *pcb);

// ================================================================================
// FUNCIONES DE AGREGAR A COLAS - ORDENADAS POR ESTADO
// ================================================================================
void add_to_new_queue(t_pcb *pcb, t_log *logger);
void add_to_ready_queue(t_pcb *pcb);
void add_to_exec_queue(t_pcb *pcb);
void add_to_blocked_queue(t_pcb *pcb);
void add_to_susp_ready_queue(t_pcb *pcb);
void add_to_susp_blocked_queue(t_pcb *pcb);
void add_to_exit_queue(t_pcb *pcb);

// ================================================================================
// FUNCIONES DE POP (EXTRAER) DE COLAS - ORDENADAS POR ESTADO
// ================================================================================
t_pcb *pop_from_new_queue(void);
t_pcb *pop_from_ready_queue(void);
t_pcb *pop_from_exec_queue(void);
t_pcb *pop_from_blocked_queue(void);
t_pcb *pop_from_susp_ready_queue(void);
t_pcb *pop_from_susp_blocked_queue(void);
t_pcb *pop_from_exit_queue(void);

// ================================================================================
// FUNCIONES DE PEEK (OBSERVAR SIN EXTRAER) DE COLAS - ORDENADAS POR ESTADO
// ================================================================================
t_pcb *peek_from_new_queue(void);
t_pcb *peek_from_ready_queue(void);
t_pcb *peek_from_exec_queue(void);
t_pcb *peek_from_blocked_queue(void);

// ================================================================================
// FUNCIONES DE SELECCIÓN POR TAMAÑO - ALGORITMO DE MENOR PROCESO
// ================================================================================
t_pcb *peek_smallest_process_from_new_queue(void);
t_pcb *peek_smallest_process_from_ready_queue(void);
t_pcb *pop_smallest_process_from_new_queue(void);
t_pcb *pop_smallest_process_from_ready_queue(void);

// ================================================================================
// FUNCIONES DE VERIFICACIÓN DE ESTADO VACÍO - ORDENADAS POR ESTADO
// ================================================================================
bool new_is_empty(void);
bool is_ready_queue_empty(void);
bool exec_is_empty(void);
bool blocked_is_empty(void);
bool susp_ready_is_empty(void);
bool susp_blocked_is_empty(void);
bool exit_is_empty(void);

// ================================================================================
// FUNCIONES DE CONTROL DE PLANIFICADORES
// ================================================================================
void trigger_lts_wait(void);
void trigger_lts_post(void);
void trigger_sts_wait(void);
void trigger_sts_post(void);
void trigger_process_ended_wait(void);
void trigger_process_ended_post(void);

// ================================================================================
// FUNCIONES DE CONTROL DE ESPACIO DE MEMORIA
// ================================================================================
void post_sem_memory_space(void);
void wait_sem_memory_space(void);
void wait_sem_memory_free(void);
void post_sem_memory_free(void);
void set_global_memory_space(bool space_available);
bool get_global_memory_space(void);

#endif // STATE_MANAGEMENT_H