#ifndef IO_MESSAGE_SERIALIZATION_H
#define IO_MESSAGE_SERIALIZATION_H

#include <stdint.h>
#include <stdlib.h>
#include <commons/log.h>
#include "../../../utils/src/utils/utils.h" // Fixed include path for the shared op_code_t enum
#include "../../kernel/src/Include/Communication/io_connections_list.h"

typedef struct
{
    uint32_t stream_size;
    uint32_t offset;
    void *stream; // Payload

} t_buffer;

typedef struct
{
    op_code_t op_code; // Update to use the shared op_code_t
    t_buffer *buffer;
} t_IoMessage;

void *serialize_send_IoName(t_log *logger, char *nombre_io, op_code_t op_code, int socket_conexion);
t_buffer *buffer_create(uint32_t size);
void buffer_destroy(t_buffer *buffer);
void buffer_add_string(t_buffer *buffer, uint32_t length, char *string);
char *buffer_read_string(t_buffer *buffer, uint32_t *length);
io_pre_received_t *deserialize_io_time(int socket_conexion);
int serialize_ended(uint32_t pid, char *device, uint32_t time, int socket_conexion);

// Memory cleanup function
void free_io_pre_received(io_pre_received_t *io);

#endif // IO_MESSAGE_SERIALIZATION_H