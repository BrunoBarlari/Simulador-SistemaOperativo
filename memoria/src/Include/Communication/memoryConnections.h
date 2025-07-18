#ifndef MEMORYCONNECTIONS_H
#define MEMORYCONNECTIONS_H
#include "../../utils/src/utils/utils.h"
#include "../../utils/src/utils/Server/include/server_connection.h"
// Forward declaration
void memory_process_connections(void *args);


int memory_handle_clients(t_log *logger, int socket_servidor);
int memory_wait_clients(t_log *logger, int socket_servidor);

#endif /* MEMORYCONNECTIONS */