#ifndef IO_CONNECTIONS_H
#define IO_CONNECTIONS_H

#include <stdbool.h>
#include "../Include/IoCommunicationProtocol.h"

void handle_kernel_messages(t_log *logger, int socket_kernel);

#endif // IO_CONNECTIONS_H