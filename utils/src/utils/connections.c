#include "utils/connections.h"

int crear_socket_servidor(t_log *logger, char *puerto_asignado)
{
  int socket_de_escucha;
  struct addrinfo hints, *server_info;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  hints.ai_flags = AI_PASSIVE;

  int err = getaddrinfo(NULL, puerto_asignado, &hints, &server_info); // Cuando tengamos el valor del puerto_asignado hay que cambiarlo
  if (err == -1)
  {
    log_error(logger, "Error al crear el socket de escucha");
  }

  socket_de_escucha = socket(server_info->ai_family,
                             server_info->ai_socktype,
                             server_info->ai_protocol);

  err = setsockopt(socket_de_escucha, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int));
  if (err == -1)
  {
    log_error(logger, "Error al crear el socket de escucha");
  }

  err = bind(socket_de_escucha, server_info->ai_addr, server_info->ai_addrlen);
  if (err == -1)
  {
    log_error(logger, "Error al hacer el bind del socket de escucha");
  }

  err = listen(socket_de_escucha, SOMAXCONN);
  if (err == -1)
  {
    log_error(logger, "Error al hacer el listen del socket de escucha");
  }

  freeaddrinfo(server_info);
  server_info = NULL;

  log_info(logger, "Socket de escucha creado correctamente en el puerto %d", socket_de_escucha);
  return socket_de_escucha;
}

int crear_conexion_cliente(t_log *logger, char *ip, char *puerto_asignado)
{
  int err;

  struct addrinfo hints, *server_info;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  err = getaddrinfo(ip, puerto_asignado, &hints, &server_info);

  int fd_conexion = socket(server_info->ai_family,
                           server_info->ai_socktype,
                           server_info->ai_protocol);

  // Error conectando
  if (connect(socket_cliente, servinfo->ai_addr, servinfo->ai_addrlen) == -1)
  {
    log_error(logger, "Error al conectar (a %s)\n", server_name);
    freeaddrinfo(servinfo);
    return 0;
  }
  else
    log_info(logger, "Cliente conectado en %s:%s (a %s)\n", ip, puerto, server_name);

  freeaddrinfo(servinfo);

  return socket_cliente;

  freeaddrinfo(server_info);
}

// CLiente para conectarse
// err = connect(fd_conexion, server_info->ai_addr, server_info->ai_addrlen);

// servidor para recibir conectante
// int fd_conexion = accept(fd_escucha, NULL, NULL);