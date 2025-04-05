#include "utils/connections.h"



int crear_socket_cliente(t_log *logger, char *ip, char *puerto_asignado)
{
  int err;

  struct addrinfo hints, *server_info;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  err = getaddrinfo(ip, puerto_asignado, &hints, &server_info);

  int socket_cliente = socket(server_info->ai_family,
                              server_info->ai_socktype,
                              server_info->ai_protocol);

  freeaddrinfo(server_info);

  return socket_cliente;
}

