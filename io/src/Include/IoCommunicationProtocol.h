#ifndef IO_COMMUNICATION_PROTOCOL_H
#define IO_COMMUNICATION_PROTOCOL_H

#include <stdbool.h>
#include <stddef.h>
#include <commons/log.h>
#include "IoMessageSerialization.h"

// Function prototypes
bool send_IoName(t_log *logger, int *socket_conexion, char *nombre_io);

#endif // IO_COMMUNICATION_PROTOCOL_H