#ifndef MEMORIA_MESSAGE_DESERIALIZATION_H_
#define MEMORIA_MESSAGE_DESERIALIZATION_H_

#include <stdint.h>
#include "../../utils/src/utils/utils.h"
#include "Include/memory_structure.h"

uint32_t deserialize_ask_for_space(int socket_connection, op_code_t* received_op_code);
int deserialize_inst_request(int socket_cpu, uint32_t* pid, uint32_t* pc, t_log* logger);
int deserialize_write(int socket_connection, uint32_t** PID, uint32_t** address, uint32_t** data_size, char** data, t_log * logger);
int deserialize_read_page_request(int socket_connection, uint32_t* pid, uint32_t* page_number, uint32_t* page_size, t_log* logger);
int serialize_memory_parameters(int socket_connection, memory_module_t* memory_module);
int serialize_instruction(int socket_connection, Instruction* inst, op_code_t op_code, t_log* logger);
void serialize_answer_space(uint32_t answer, int socket_connection);
t_mmu_request* deserialize_mmu_request(int socket, t_log* logger, memory_module_t* g_memory_module);
#endif /* MEMORIA_MESSAGE_DESERIALIZATION_H_ */ 