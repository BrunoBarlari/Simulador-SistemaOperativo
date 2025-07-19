#ifndef KERNEL_MESSAGE_SERIALIZATION_H_
#define KERNEL_MESSAGE_SERIALIZATION_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include "../../utils/src/utils/utils.h"
#include "io_connections_list.h"
#include "../state_managment.h"

// Define message structure types
typedef struct
{
    uint32_t stream_size;
    uint32_t offset;
    void *stream; // Payload
} t_buffer1;

typedef struct
{
    uint32_t op_code;
    t_buffer1 *buffer;
} t_message;

typedef struct
{
    uint32_t process_size;
    char *pseudocode;
    uint32_t pid;
} t_process_recv;

// Function prototypes
void serialize_ask_for_space(uint32_t pid, uint32_t process_size, int socket_conexion,op_code_t op_code);
void *serialize_send_process(uint32_t pid, u_int32_t pc, op_code_t op_code, int socket_conexion);
bool deserialize_recv_ask_for_space(int socket_conection);
char *deserialize_send_IoName(int socket_conection);
void *serialize_io_time(uint32_t time, uint32_t pid, op_code_t op_code, int socket_conexion);
// io_received_t *deserialize_io_time(int socket_conexion);
t_process_recv *deserialize_process_recv(int socket_conection);
io_pre_received_t *deserialize_io_request(int socket_conexion);
void *serialize_pid(op_code_t op_code, uint32_t pid, int socket_conexion);
void *serialize_send_pseudocode(op_code_t op_code, uint32_t pid, char *pseudocodefile, uint32_t size, int socket_conexion);
void *serialize_pid2(op_code_t op_code, uint32_t pid, int socket_conexion);

// Memory cleanup functions
void free_io_pre_received(io_pre_received_t *io);
void free_process_recv(t_process_recv *process);

#endif /* KERNEL_MESSAGE_SERIALIZATION_H_ */