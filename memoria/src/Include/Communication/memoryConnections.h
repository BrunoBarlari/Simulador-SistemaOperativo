#ifndef MEMORYCONNECTIONS
#define MEMORYCONNECTIONS
#include "../../utils/src/utils/utils.h"

int memory_handle_clients(t_log *logger, int socket_servidor);
int memory_wait_clients(t_log *logger, int socket_servidor);
static void memory_process_connections(void *args);

#endif /* MEMORYCONNECTIONS */ 