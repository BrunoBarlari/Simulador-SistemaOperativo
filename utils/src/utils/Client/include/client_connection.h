#ifndef CLIENT_CONNECTION_H_
#define CLIENT_CONNECTION_H_

#include <inttypes.h>
#include <sys/socket.h>
#include <unistd.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>
#include <commons/collections/list.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netdb.h>
#include <commons/log.h>
#include <string.h>
#include <stdlib.h>
#include "../../kernel/src/Include/Communication/KernelCommunicationProtocol.h"
#include "../../utils/src/utils/utils.h"


int create_socket_client(t_log *logger, char *ip, char *port, int *socket_client);

#endif