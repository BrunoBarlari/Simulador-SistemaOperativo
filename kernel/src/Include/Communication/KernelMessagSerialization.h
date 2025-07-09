#ifndef KERNEL_MESSAGE_SERIALIZATION_H_
#define KERNEL_MESSAGE_SERIALIZATION_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include "../../utils/src/utils/utils.h"
#include "./Include/Communication/io_connections_list.h"

// Define message structure types
typedef struct
{
    uint32_t stream_size;
    uint32_t offset;
    void *stream; // Payload
} t_buffer;

typedef struct
{
    uint32_t op_code;
    t_buffer *buffer;
} t_message;

typedef struct
{
    uint32_t process_size;
    char *pseudocode;
    uint32_t pid;
} t_process_recv;

// Function prototypes
void *serialize_ask_for_space(uint32_t process_size, op_code_t op_code, int socket_conexion);
void *serialize_send_process(uint32_t pid, u_int32_t pc, op_code_t op_code, int socket_conexion);
bool deserialize_recv_ask_for_space(int socket_conection);
char *deserialize_send_IoName(int socket_conection);
void *serialize_io_time(uint32_t time, op_code_t op_code, int socket_conexion);
t_process_recv *deserialize_process_recv(int socket_conection);
io_received_t *deserialize_io_request(socket_conexion);

#endif /* KERNEL_MESSAGE_SERIALIZATION_H_ */