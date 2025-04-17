#ifndef KERNEL_MESSAGE_SERIALIZATION_H_
#define KERNEL_MESSAGE_SERIALIZATION_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>

// Define message structure types
typedef struct
{
    uint32_t stream_size;
    uint32_t offset;
    void *stream; // Payload
} t_buffer;

typedef struct
{
    int op_code;
    t_buffer *buffer;
} t_IoMessage;

// Function prototypes
char *deserialize_send_IoName(int socket_conection);

#endif /* KERNEL_MESSAGE_SERIALIZATION_H_ */