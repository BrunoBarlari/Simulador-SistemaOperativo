#ifndef KERNEL_STRUCTURE_H_
#define KERNEL_STRUCTURE_H_

#include "../../utils/src/utils/utils.h" // Para timespec_diff_ns
#include "../Include/process_structure.h"
#include "../Include/kernel_config.h"
#include "../Include/state_managment.h"
#include <stdint.h>
#include <time.h>
#include <commons/collections/list.h>
#include <pthread.h> // Para pthread_t

// Prototipos de funciones (opcional, pero buena práctica)
t_pcb *create_pcb(int pid, char *pseudocode_file, int size, t_kernel_config *config, t_log *logger);
void destroy_pcb(t_pcb *pcb, t_log *logger);
void transition_state(t_pcb *pcb, t_process_state new_state, t_log *logger);
void update_state_metrics(t_pcb *pcb);
void update_time_metrics(t_pcb *pcb, t_process_state old_state);
void print_pcb_metrics(t_pcb *pcb, t_log *logger);
int calculate_next_burst(t_pcb *pcb, t_kernel_config *config);
const char *process_state_to_string(t_process_state state);

#endif /* KERNEL_STRUCTURE_H_ */
