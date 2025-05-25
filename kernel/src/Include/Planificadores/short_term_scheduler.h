#ifndef SHORT_TERM_SCHEDULER_H
#define SHORT_TERM_SCHEDULER_H

#include <pthread.h>
#include <semaphore.h>
#include <commons/log.h>
#include <commons/collections/queue.h>
#include <commons/collections/list.h>
// #include "kernel_config.h"     // For t_kernel_config
#include "Include/kernel_config.h"
#include "Include/kernel_structure.h"
#include "Include/state_managment.h"
#include "Include/process_structure.h"
#include "Include/Communication/cpu_connections_list.h"
#include "Include/Communication/KernelConnections.h"
#include "Include/Communication/KernelMessagSerialization.h"
#include "../../utils/src/utils/utils.h" // For op_code_t enum

// Arguments for the Short-Term Scheduler thread
typedef struct
{
    t_log *logger;
    t_kernel_config *kernel_config;
    volatile bool *kernel_running_flag; // Pointer to the global running flag

    pthread_mutex_t *mutex_ready_queue;
    t_queue *ready_queue; // Queue of t_pcb*

    pthread_mutex_t *mutex_cpu_list; // Mutex for the list of CPU connections
    t_list *cpu_connections_list;    // List of cpu_connection_t*

    // Mutex to protect shared PCB lists and individual PCB states during transitions.
    // This could be a single coarse-grained mutex or multiple fine-grained ones.
    pthread_mutex_t *mutex_process_lists_and_pcbs;

    sem_t *sem_sts_trigger; // Semaphore to activate the STS planning cycle
                            // Posted when:
                            // 1. A process enters READY.
                            // 2. A CPU becomes free.
                            // 3. (For SRT) A preemption check might be triggered.
} sts_args_t;

// Function prototype for the short-term scheduler loop
void *short_term_scheduler_loop(void *void_args);

#endif // SHORT_TERM_SCHEDULER_H