#ifndef IO_COMMUNICATION_PROTOCOL_H
#define IO_COMMUNICATION_PROTOCOL_H

#include <stdbool.h>     // For boolean types
#include <stddef.h>      // For size_t
#include <commons/log.h> // For t_log

// Define operation codes
typedef enum
{
  HANDSHAKE = 1
} op_code_t;

// Function declarations
bool send_handshake(int socket_conexion, t_log *logger);


#endif