#ifndef MEMORYCONNECTIONS_H
#define MEMORYCONNECTIONS_H
#include "../../utils/src/utils/utils.h"
#include "../../utils/src/utils/Server/include/server_connection.h"
#include "./Include/Communication/memoryCommunicationProtocol.h"


int memory_handle_clients(t_log *logger, int socket_servidor);
int memory_wait_clients(t_log *logger, int socket_servidor);

#endif /* MEMORYCONNECTIONS */