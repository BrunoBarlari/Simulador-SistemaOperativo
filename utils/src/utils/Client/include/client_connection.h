#ifndef CLIENT_CONNECTION_H_
#define CLIENT_CONNECTION_H_

// Standard C libraries
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdint.h>
#include <inttypes.h>
#include <unistd.h>

// Socket libraries
#include <sys/socket.h>
#include <netdb.h>

// Commons libraries
#include <commons/log.h>
#include <commons/config.h>
#include <commons/string.h>
#include <commons/collections/list.h>

// Project specific includes
#include "utils/utils.h"

int create_socket_client(t_log *logger, char *ip, char *port, int *socket_client);

#endif /* CLIENT_CONNECTION_H_ */