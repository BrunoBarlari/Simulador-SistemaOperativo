#ifndef STATE_MANAGEMENT_H
#define STATE_MANAGEMENT_H

// #include "../Include/kernel_structure.h" // Para t_pcb (asumo que está definido ahí)
#include "../Include/process_structure.h"
#include <commons/collections/queue.h>
#include <pthread.h>
#include <stdio.h>  // Para perror en caso de error
#include <stdlib.h> // Para exit
#include <commons/log.h>

#include <semaphore.h> // Para sem_t

#include <stdbool.h>

// Enum for process states

// Function prototypes
void initialize_state_queues_and_mutexes(t_log *logger);
void destroy_state_queues_and_mutexes(t_log *logger);

void transition_state(t_pcb *pcb, t_process_state new_state, t_log *logger);

void add_to_pcb_list(t_pcb *pcb);

void add_to_new_queue(t_pcb *pcb, t_log *logger);
void add_to_ready_queue(t_pcb *pcb);
void add_to_blocked_queue(t_pcb *pcb);
void add_to_susp_ready_queue(t_pcb *pcb);
void add_to_exit_queue(t_pcb *pcb);
void add_to_exec_queue(t_pcb *pcb);
void add_to_blocked_queue(t_pcb *pcb);
void add_to_susp_ready_queue(t_pcb *pcb);
void add_to_susp_blocked_queue(t_pcb *pcb);
void add_to_exit_queue(t_pcb *pcb);
void add_to_exec_queue(t_pcb *pcb);
void add_to_blocked_queue(t_pcb *pcb);
void add_to_susp_ready_queue(t_pcb *pcb);
void add_to_susp_blocked_queue(t_pcb *pcb);

t_pcb *pop_from_new_queue();
t_pcb *pop_from_ready_queue();

t_pcb *pop_smallest_process_from_new_queue();
t_pcb *peek_smallest_process_from_new_queue();

t_pcb *pop_smallest_process_from_ready_queue();
t_pcb *peek_smallest_process_from_ready_queue();

t_pcb *peek_from_ready_queue();
t_pcb *peek_from_new_queue();

bool new_is_empty();
bool is_ready_queue_empty();
bool susp_ready_is_empty();

void trigger_lts_wait();
void trigger_sts_wait();
void trigger_lts_post();
void trigger_sts_post();
void trigger_post();

//
void mutex_lock_new();
void mutex_unlock_new();
void mutex_lock_ready();
void mutex_unlock_ready();
void mutex_lock_exec();
void mutex_unlock_exec();
void mutex_lock_blocked();
void mutex_unlock_blocked();
void mutex_lock_susp_ready();
void mutex_unlock_susp_ready();
void mutex_lock_susp_blocked();
void mutex_unlock_susp_blocked();
void mutex_lock_exit();
void mutex_unlock_exit();
void mutex_lock_pcb_list();
void mutex_unlock_pcb_list();

#endif // STATE_MANAGEMENT_H