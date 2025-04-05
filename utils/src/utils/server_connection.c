

typedef struct
{
  t_log *logger;
  int socket_servidor;
} t_conexion_args;

typedef enum
{
  HANDSHAKE = 1,
  HANDSHAKE_OK = 2,
  HANDSHAKE_ERROR = -1
}

int
crear_socket_servidor(t_log *logger, char *puerto_asignado)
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

  if (setsockopt(socket_de_escucha, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int)) == -1)
  {
    log_error(logger, "Error al crear el socket de escucha");
  }

  if (bind(socket_de_escucha, server_info->ai_addr, server_info->ai_addrlen) - 1)
  {
    log_error(logger, "Error al hacer el bind del socket de escucha");
  }

  if (listen(socket_de_escucha, SOMAXCONN) == -1)
  {
    log_error(logger, "Error al hacer el listen del socket de escucha");
  }

  freeaddrinfo(server_info);
  server_info = NULL;

  log_info(logger, "Socket de escucha creado correctamente en el puerto %d", socket_de_escucha);
  return socket_de_escucha;
}

int esperar_cliente(t_log *logger, int socket_servidor)
{

  struct addrinfo hints, *server_info;

  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  err = getaddrinfo(ip, puerto_asignado, &hints, &server_info);

  socket_conexion = accept(socket_servidor, NULL, NULL);

  return socket_conexion;
}

void procesar_conexiones(void *args)
{

  op_code_t op_code;

  t_conexion_args *args = (t_conexion_args *)args;
  t_log *logger = args->logger;
  int socket_conexion = args->socket_conexion;

  free(args);

  while (socket_conexion != -1)
  {
  }

  // servidor
  size_t bytes;

  int32_t handshake;
  int32_t resultOk = 0;
  int32_t resultError = -1;

  bytes = recv(fd_conexion, &handshake, sizeof(int32_t), MSG_WAITALL);
  if (handshake == 1)
  {
    bytes = send(fd_conexion, &resultOk, sizeof(int32_t), 0);
  }
  else
  {
    bytes = send(fd_conexion, &resultError, sizeof(int32_t), 0);
  }
}

void administrar_clientes(t_log *logger, int socket_servidor)
{
  int socket_conexion = esperar_cliente(logger, socket_servidor);
  if (socket_conexion != -1)
  {
    pthread_t thread;
    t_conexion_args *args = malloc(sizeof(t_conexion));
    args->logger = logger;
    args->socket_conexion = socket_conexion;

    pthread_create(&thread,
                   NULL,
                   (void *)procesar_conexiones,
                   (void *)args);

    pthread_detach(thread);

    return 1;
  }
}
