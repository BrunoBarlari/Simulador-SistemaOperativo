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
#include <commons/collections/queue.h>

typedef enum
{
    // Module identifiers
    IO_MODULE = 1,
    KERNEL_MODULE = 2,
    CPU_MODULE = 3,
    MEMORIA_MODULE = 4,

    // Handshake types (from kernel, CPU, and IO modules)
    HANDSHAKE = 10,
    HANDSHAKEIO = 11,
    HANDSHAKEDISPATCH = 12,
    HANDSHAKEINTERRUPT = 13,
    HANDSHAKEMEMORIA = 14,

    // Syscalls
    SYS_INIT_PROC = 20,
    SYS_EXIT = 21,
    SYS_DUMP_MEMORY = 22,
    SYS_DUMP_MEMORY_OK=30,
    SYS_DUMP_MEMORY_BAD=31,
    SYS_IO = 23,

    ASK_FOR_SPACE = 24,
    ANSWER_SPACE=25,
    SEND_PROCESS=26,
    MEMORY_ENDED_PROCESS=27,
    IO_FINISHED_OK=28,
    IO_FINISHED_BAD=29,
    
    //Instruction operations
    NOOP = 40,
    READ = 41,
    WRITE = 42,
    GOTO = 43,
    IO_INSTRUCTION = 44,
    INIT_PROC = 45,
    DUMP_MEMORY = 46,
    EXIT_INSTRUCTION = 47,

    // CPU operations
    INST_REQUEST = 48,
    SUSP_PROCESS=49,
    DES_SUSP_PROCESS=50,
    MEM_PARAMETERS=51,
    DESALOJO=52,
    INIT_PROC_MEM=53,
    MMU_ADDRESS_TRANSLATION = 54,
    PAGE_CONTENT = 55,
    WRITE_OK = 56,
    WRITE_BAD = 57
} op_code_t;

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
    int PID;
    int PC;
} t_proceso_cpu;

typedef struct {
    uint32_t pid;
    uint32_t levels;
    uint32_t* entries;
} t_mmu_request;

// Function prototypes
char *get_config(char *path, char *value, t_log *logger);
void *serialize_message(t_log *logger, void *mensaje, uint32_t data_size, op_code_t op_code, int socket_conexion);
void *deserialize_message(int socket_conection, t_log *logger);

#endif // UTILS_H