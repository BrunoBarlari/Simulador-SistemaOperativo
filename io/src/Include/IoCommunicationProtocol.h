#ifndef IO_COMMUNICATION_PROTOCOL_H
#define IO_COMMUNICATION_PROTOCOL_H

#include <stdbool.h>                                                            // For boolean types
#include <stddef.h>                                                             // For size_t
#include <commons/log.h>                                                        // For t_log
#include "../../kernel/src/Include/Communication/KernelCommunicationProtocol.h" //For op_code_t
#include "../Include/IoMessageSerialization.h"

// Define operation codes
bool send_IoName(t_log *logger, int *socket_conexion, char *nombre_io);

#endif