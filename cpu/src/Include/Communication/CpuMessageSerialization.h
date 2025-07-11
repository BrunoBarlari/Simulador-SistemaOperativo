#ifndef CPU_MESSAGE_SERIALIZATION_H
#define CPU_MESSAGE_SERIALIZATION_H
#include "Include/cpu_main.h"


int deserialize_process(t_cycle_process *process_context);

int serialize_send_inst_request(t_cycle_process *process_context);

int deserialize_mem_instruction(t_cycle_process *process_context);

int serialize_init_proc(int socket_memoria, char *path, int size, t_log *logger);

int serialize_io_instruction(t_cycle_process *process_context, char *device, uint32_t time);

int send_dump_memory(t_cycle_process *process_context);

int send_exit(t_cycle_process *process_context);

int deserialize_mem_params(t_cycle_process *process_context, t_mem_params *mem_params);

#endif // CPU_MESSAGE_SERIALIZATION_H



