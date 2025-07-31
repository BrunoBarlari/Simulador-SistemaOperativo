#ifndef MEMORYCOMMUNICATIONPROTOCOL_H_
#define MEMORYCOMMUNICATIONPROTOCOL_H_
#include "../memory_structure.h"
#include "../memoriaMessageDeserialize.h"

void memory_process_connections(void *args);

// Función para inicializar el módulo de memoria global
void init_memory_module_global(memory_module_t* memory_module);

// Funciones para manejar diferentes tipos de mensajes
void handle_memory_parameters(int socket_connection, t_log* logger);
void handle_ask_for_space(int socket_connection, t_log* logger);
void handle_memory_dump(int socket_connection, t_log* logger);
void handle_process_exit(int socket_connection, t_log* logger);
void handle_init_process(int socket_connection, t_log* logger);
void handle_suspend_process(int socket_connection, t_log* logger,uint32_t retardo_swap);
void handle_desuspend_process(int socket_connection, t_log* logger,uint32_t retardo_swap);
void handle_instruction_request(int socket_connection, t_log* logger,uint32_t retardo_memoria);
void handle_read_memory(int socket_connection, t_log* logger);
void handle_write_memory(int socket_connection, t_log* logger);
void handle_mmu_translation(int socket_conexion, t_log* logger);
void handle_init_proc_mem(int socket_connection, t_log* logger);

// Funciones auxiliares para enviar respuestas
void send_memory_parameters(int socket_connection, memory_module_t* memory_module, t_log* logger);
void send_dump_response(int socket_connection, bool success, t_log* logger);
void send_exit_response(int socket_connection, bool success, t_log* logger);
void send_suspend_response(int socket_connection, bool success, t_log* logger);
void send_desuspend_response(int socket_connection, bool success, t_log* logger);
void send_instruction_response(int socket_connection, Instruction* instruction, t_log* logger);
void send_read_response(int socket_connection, void* data, uint32_t size, bool success, t_log* logger);
void send_write_response(int socket_connection, bool success, t_log* logger);
void send_mmu_translation(int socket_connection, t_mmu_request* request, t_log* logger);

#endif /* MEMORYCOMMUNICATIONPROTOCOL_H_ */