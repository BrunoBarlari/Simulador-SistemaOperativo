#ifndef CPU_INIT_H
#define CPU_INIT_H

#include "Include/cpu_main.h"
#include "Include/Communication/CpuCommunicationProtocol.h"
#include "Include/Instrucitions_process/cache_module.h"


t_log * log_cpu_create(int cpu_id, int log_level);
void * initialize_process_context(t_cycle_process *process_context, int socket_dispatch, int socket_interrupt, int socket_memoria,t_log *logger);
void * initialize_semaphores();
void * initialize_cache_params(int max_entries, int page_size, const char* algoritmo, t_log *logger);
int handshake_with_dispatch(int cpu_id, t_cycle_process *process_context);
int handshake_with_interrupt(int cpu_id, t_cycle_process *process_context);
int handshake_with_memory(t_cycle_process *process_context);
int validate_arguments(int argc, char *argv[]);
//int throw_threads(t_cycle_process *process_context);



#endif // CPU_INIT_H