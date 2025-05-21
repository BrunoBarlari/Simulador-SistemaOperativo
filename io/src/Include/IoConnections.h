#ifndef IO_CONNECTIONS_H
#define IO_CONNECTIONS_H

#include <stdbool.h>
#include <commons/log.h>
#include "../../utils/src/utils/utils.h"

// Function prototypes
void handle_kernel_messages(t_log *logger, int socket_kernel);

#endif // IO_CONNECTIONS_H