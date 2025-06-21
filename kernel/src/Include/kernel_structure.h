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

// =============================================================================
// PROTOTIPOS DE FUNCIONES PÚBLICAS
// =============================================================================

t_pcb *create_pcb(char *pseudocode_file, int size, t_kernel_config *config, t_log *logger);
void destroy_pcb(t_pcb *pcb, t_log *logger);
void update_state_metrics(t_pcb *pcb);
void update_time_metrics(t_pcb *pcb, t_process_state old_state);
void print_pcb_metrics(t_pcb *pcb, t_log *logger);
int calculate_next_burst(t_pcb *pcb, t_kernel_config *config);
const char *process_state_to_string(t_process_state state);
uint64_t timespec_diff_ns(struct timespec *start, struct timespec *end);

// =============================================================================
// PROTOTIPOS DE FUNCIONES AUXILIARES PRIVADAS
// =============================================================================

static void _initialize_state_metrics(t_pcb *pcb);
static void _initialize_time_metrics(t_pcb *pcb);
static void _initialize_scheduling_fields(t_pcb *pcb, t_kernel_config *config);
static void _initialize_suspension_fields(t_pcb *pcb);
static void _initialize_io_fields(t_pcb *pcb);

#endif /* KERNEL_STRUCTURE_H_ */
