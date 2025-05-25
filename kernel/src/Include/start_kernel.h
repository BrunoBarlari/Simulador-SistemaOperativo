#ifndef START_KERNEL_H
#define START_KERNEL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h> // Para sem_t, sem_init, sem_post, sem_destroy
#include <commons/log.h>
#include <commons/config.h>
#include "Include/kernel_config.h"
#include "Include/kernel_structure.h"
#include "Include/Communication/KernelConnections.h"
#include "Include/Planificadores/long_term_scheduler.h"
#include "Include/Planificadores/short_term_scheduler.h"
#include "Include/Planificadores/medium_term_scheduler.h"
#include "Include/state_managment.h"



// Function declarations and necessary includes for starting the kernel

int start_kernel_scheduler(t_log *logger, t_kernel_config *kernel_config, char *initial_pseudocode_file, int initial_process_size);
void kernel_main_loop(t_log *logger, t_kernel_config *kernel_config);


#endif // START_KERNEL_H