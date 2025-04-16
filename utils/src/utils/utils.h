#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "commons/log.h"
#include "commons/config.h"
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>

typedef enum
{	
	IO = 1,
    KERNEL = 2,
	CPU = 3,
	MEMORIA = 4
    
} op_code;

typedef struct
{
    uint32_t stream_size;
    void *stream; // Payload

} t_buffer_V2;

typedef struct
{
    op_code op_code;
    t_buffer_V2 *buffer;
} t_paquete;

// Function prototypes
// TODO: Incluir las otras funciones de utils
char *get_config(char *path, char *value, t_log *logger);
void* serialize_message(t_log* logger, void* mensaje, uint32_t data_size, op_code op_code, int socket_conexion);
void* deserialize_message(int socket_conection, t_log *logger);


#endif // UTILS_H