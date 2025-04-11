#ifndef SERVER_CONNECTION_H_
#define SERVER_CONNECTION_H_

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

typedef enum
{
  HANDSHAKE = 1

} op_code_t;

typedef struct
{
  t_log *logger;
  int socket_conexion;
} t_conexion_args;

int create_socket_server(t_log *logger, char *ip, char *port);
int wait_clients(t_log *logger, int socket_servidor);
int handle_clients(t_log *logger, int socket_servidor);
void process_connections(void *args);
void close_connections(t_log *logger, int socket, t_config *config);

#endif