#ifndef CPU_CONNECTIONS_LIST_H_
#define CPU_CONNECTIONS_LIST_H_

#include <commons/log.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum
#include "Include/process_structure.h"
// #include <commons/collections/queue.h> // No longer needed
#include <commons/collections/list.h> // Added for t_list
#include "Include/state_managment.h"  // Include for semaphores and state management functions

typedef struct
{
    int dispatch_id; // ID for dispatch connection
    int socket_dispatch;
    int interrupt_id; // ID for interrupt connection
    int socket_interrupt;
    t_pcb *process_in_charge; // PCB of the process currently assigned to this CPU entry
} CPUs_conectadas_t;

// Function declarations
void init_cpus_connected_list(void); // Added declaration
void manage_cpu_dispatch_connection(int cpu_id, int socket_dispatch);
void manage_cpu_interrupt_connection(int cpu_id, int socket_interrupt);
CPUs_conectadas_t *find_free_cpu(t_log *logger);
CPUs_conectadas_t *find_cpu_with_longest_remaining_time(t_log *logger, uint32_t min_remaining_time);
void liberar_process_in_charge_por_socket_dispatch(int socket_dispatch);

// Consider adding a function to remove/cleanup CPU connections if needed

#endif /* CPU_CONNECTIONS_LIST_H_ */