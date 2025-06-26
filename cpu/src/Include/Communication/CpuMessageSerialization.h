#ifndef CPU_MESSAGE_SERIALIZATION_H
#define CPU_MESSAGE_SERIALIZATION_H
#include "Include/cpu_main.h"


int deserialize_process(t_cycle_process *process_context);

int serialize_send_inst_request(t_cycle_process *process_context);

int deserialize_mem_instruction(t_cycle_process *process_context);

int serialize_init_proc(int socket_memoria, char *path, int size, t_log *logger);

#endif // CPU_MESSAGE_SERIALIZATION_H



