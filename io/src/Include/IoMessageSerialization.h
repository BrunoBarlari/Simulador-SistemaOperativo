#ifndef IO_MESSAGE_SERIALIZATION_H
#define IO_MESSAGE_SERIALIZATION_H

#include <stdint.h>
#include <stdlib.h>
#include "../../kernel/src/Include/Communication/KernelCommunicationProtocol.h"

typedef enum
{
    HANDSHAKE_KERNEL = 1
} op_code_io_t;

typedef struct
{
    uint32_t stream_size;
    uint32_t offset;
    void *stream; // Payload

} t_buffer;

typedef struct
{
    op_code_io_t op_code;
    t_buffer *buffer;
} t_IoMessage;

void *serialize_send_IoName(t_log *logger, char *nombre_io, op_code_io_t op_code, int socket_conexion);
t_buffer *buffer_create(uint32_t size);
void buffer_destroy(t_buffer *buffer);
void buffer_add_string(t_buffer *buffer, uint32_t length, char *string);
char *buffer_read_string(t_buffer *buffer, uint32_t *length);
//char *deserialize_send_IoName(int socket_conection);

#endif // IO_MESSAGE_SERIALIZATION_H