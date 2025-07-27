#ifndef CPU_MESSAGE_SERIALIZATION_H
#define CPU_MESSAGE_SERIALIZATION_H
#include "Include/cpu_main.h"
#include "Include/Instrucitions_process/cycle_process.h"
#include "Include/Instrucitions_process/mmu_module.h"

int deserialize_process(t_cycle_process *process_context);

int deserialize_mem_params(t_cycle_process *process_context);

int deserialize_mem_instruction(t_cycle_process *process_context);

int serialize_send_inst_request(t_cycle_process *process_context);

int serialize_write_to_mem(t_cycle_process *process_context, uint32_t write_address, uint32_t write_data_size, char *write_data);

int serialize_mmu_request(uint32_t* entradas, uint32_t niveles, t_cycle_process* process_context);

int serialize_init_proc(int socket_memoria, char *path, int size, t_log *logger);

int serialize_io_instruction(t_cycle_process *process_context, char *device, uint32_t time);

int serialize_read_page_from_mem(t_cycle_process *process_context, uint32_t page_number, uint32_t page_size);

int send_dump_memory(t_cycle_process *process_context);

int send_exit(t_cycle_process *process_context);

int send_process_to_kernel(t_cycle_process *process_context);

int send_write_to_mem(t_cycle_process *process_context, uint32_t write_address, uint32_t write_data_size, char *write_data);

int receive_page_content(t_cycle_process *process_context, uint32_t page_size, char **page_content);


#endif // CPU_MESSAGE_SERIALIZATION_H