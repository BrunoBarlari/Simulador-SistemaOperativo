#ifndef IO_MESSAGE_SERIALIZATION_H
#define IO_MESSAGE_SERIALIZATION_H

#include <stdint.h>
#include <stdlib.h>

typedef struct
{
    uint32_t stream_size;
    uint32_t offset;
    void *stream; // Payload

} t_buffer;

typedef struct
{
    op_code_t op_code;
    t_buffer *buffer;
} t_IoMessage;



#endif // IO_MESSAGE_SERIALIZATION_H