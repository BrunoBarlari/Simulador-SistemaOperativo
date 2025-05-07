#ifndef STATE_MANAGEMENT_H
#define STATE_MANAGEMENT_H

#include <commons/collections/queue.h>
#include <pthread.h>
#include <stdio.h>                       // Para perror en caso de error
#include <stdlib.h>                      // Para exit
#include "../Include/kernel_structure.h" // Para t_pcb (asumo que está definido ahí)

#include <stdbool.h>

// Enum for process states

// Function prototypes
void initialize_state_queues_and_mutexes(t_log *logger);
void destroy_state_queues_and_mutexes(t_log *logger);
void add_to_new_queue(t_pcb *pcb);
void add_to_ready_queue(t_pcb *pcb);
t_pcb *pop_from_new_queue();
t_pcb *pop_from_ready_queue();

#endif // STATE_MANAGEMENT_H