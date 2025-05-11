#ifndef UTILS_H
#define UTILS_H

// Standard C libraries
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <unistd.h>
#include <signal.h>
#include <semaphore.h>

// Networking
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>

// Threading
#include <pthread.h>
#include <errno.h>

// Commons libraries
#include <commons/log.h>
#include <commons/config.h>

typedef enum
{
    // Module identifiers
    IO = 1,
    KERNEL = 2,
    CPU = 3,
    MEMORIA = 4,

    // Handshake types (from kernel, CPU, and IO modules)
    HANDSHAKE = 10,
    HANDSHAKEIO = 11,
    HANDSHAKEDISPATCH = 12,
    HANDSHAKEINTERRUPT = 13,
    HANDSHAKEMEMORIA = 14,

    // Add other operation codes here as needed

} op_code_t;

typedef enum
{
    // Instruction types
    NOOP = 20,
    READ = 21,
    WRITE = 22,
    GOTO = 23,
    IO_INSTRUCTION = 24,
    INIT_PROC = 25,
    DUMP_MEMORY = 26,
    EXIT = 27,

} instruction_t;

typedef struct
{
    uint32_t stream_size;
    void *stream; // Payload

} t_buffer_V2;

typedef struct
{
    op_code_t op_code; // Update to use op_code_t
    t_buffer_V2 *buffer;
} t_paquete;

typedef struct
{
    uint32_t PID;
    uint32_t PC;            
} t_proceso_cpu;

// Function prototypes
char *get_config(char *path, char *value, t_log *logger);
void *serialize_message(t_log *logger, void *mensaje, uint32_t data_size, op_code_t op_code, int socket_conexion);
void *deserialize_message(int socket_conection, t_log *logger);

#endif // UTILS_H