#include "../Include/Communication/KernelConnections.h"

// uint8_t generate_server_connections(t_log *logger, *socket_cpu_dispatch, int *socket_cpu_interrupt, int *socket_io)
// {

//   // CPU DISPATCH
//   char *dispatch_ip = "127.0.0.1";
//   char *dispatch_port = "8001";
//   *socket_cpu_dispatch = create_socket_server(logger, dispatch_ip, dispatch_port);

//   if (*socket_cpu_dispatch != -1)
//   {
//     log_info(logger, "Socket CPU Dispatch creado y escuchando en %s:%s\n", dispatch_ip, dispatch_port);
//   }

//   // CPU INTERRUPT
//   char *interrupt_ip = "127.0.0.1";
//   char *interrupt_port = "8004";

//   *socket_cpu_interrupt = create_socket_server(logger, interrupt_ip, interrupt_port);

//   if (*socket_cpu_interrupt != -1)
//   {
//     log_info(logger, "Socket CPU Interrupt creado y escuchando en %s:%s\n", interrupt_ip, interrupt_port);
//   }

//   // IO
//   char *io_ip = "127.0.0.1";
//   char *io_port = "8003";

//   *socket_io = create_socket_server(logger, io_ip, io_port);

//   if (*socket_io != -1)
//   {
//     log_info(logger, "Socket IO creado y escuchando en %s:%s\n", io_ip, io_port);
//   }

//   return *socket_cpu_dispatch != -1 && *socket_cpu_interrupt != -1 && *socket_io != -1;
// }

void *listener_thread_routine(void *arg)
{
  t_listener_args *listener_args = (t_listener_args *)arg;
  int socket_escucha = listener_args->socket_escucha;
  t_log *logger = listener_args->logger;
  // void (*procesador_conexion_ptr)(void*) = listener_args->procesador_conexion; //Pasarle funcion para procesar los mensajes

  log_info(logger, "Hilo escuchador iniciado para socket %d", socket_escucha);

  while (1)
  {
    int socket_conexion_cliente = wait_clients(logger, socket_escucha);

    if (socket_conexion_cliente != -1)
    {
      pthread_t working_thread;
      t_conexion_args *args_trabajador = malloc(sizeof(t_conexion_args));

      if (args_trabajador == NULL)
      {
        log_error(logger, "Error al alocar memoria para args del trabajador");
        continue;
      }

      args_trabajador->logger = logger;
      args_trabajador->socket_conexion = socket_conexion_cliente;

      // if (socket_escucha == *socket_cpu_dispatch)
      // {
      //   log_info(logger, "New client connected to CPU Dispatch");
      // }
      // else if (socket_escucha == *socket_cpu_interrupt)
      // {
      //   log_info(logger, "New client connected to CPU Interrupt");
      // }
      // else if (socket_escucha == *socket_io)
      // {
      //   log_info(logger, "New client connected to IO");
      // }

      // Lanzas la función que maneja la lógica del cliente (tu process_connections)
      int create_result = pthread_create(&working_thread, NULL, (void *)process_connections, (void *)args_trabajador);

      if (create_result != 0)
      {
        log_error(logger, "Error al crear hilo trabajador: %s", strerror(create_result));
        free(args_trabajador);
        close(socket_conexion_cliente);
      }
      else
      {
        pthread_detach(working_thread);
        log_info(logger, "Hilo trabajador lanzado para cliente en socket %d", socket_conexion_cliente);
      }
    }
    else
    {
      log_error(logger, "Error al esperar cliente en socket %d. Saliendo del hilo escuchador.", socket_escucha);
      break;
    }
  }

  free(listener_args);
  log_info(logger, "Hilo escuchador para socket %d finalizado.", socket_escucha);
  return NULL;
}

int iniciar_servidores_kernel(t_log *logger /*, t_kernel_config* config */)
{
  int socket_escucha_cpu_dispatch;
  int socket_escucha_cpu_interrupt;
  int socket_escucha_io;

  // ---- Crear Sockets de Escucha ----
  // Aquí podrías leer los puertos del config si lo pasas como argumento
  // O asumir que ya están cargados en una variable global/singleton de config
  char *dispatch_port = "8001";  // Leer de config->puerto_escucha_dispatch;
  char *interrupt_port = "8004"; // Leer de config->puerto_escucha_interrupt;
  char *io_port = "8003";        // Leer de config->puerto_escucha_io;
  char *listen_ip = "127.0.0.1"; // Escuchar en todas las interfaces

  socket_escucha_cpu_dispatch = create_socket_server(logger, listen_ip, dispatch_port);
  socket_escucha_cpu_interrupt = create_socket_server(logger, listen_ip, interrupt_port);
  socket_escucha_io = create_socket_server(logger, listen_ip, io_port);

  if (socket_escucha_cpu_dispatch == -1 || socket_escucha_cpu_interrupt == -1 || socket_escucha_io == -1)
  {
    log_error(logger, "Error al crear uno o más sockets de escucha.");
    // Liberar los que se hayan podido crear
    if (socket_escucha_cpu_dispatch != -1)
      close(socket_escucha_cpu_dispatch);
    if (socket_escucha_cpu_interrupt != -1)
      close(socket_escucha_cpu_interrupt);
    if (socket_escucha_io != -1)
      close(socket_escucha_io);
    return -1;
  }
  log_info(logger, "Sockets de escucha creados: Dispatch(%d), Interrupt(%d), IO(%d)",
           socket_escucha_cpu_dispatch, socket_escucha_cpu_interrupt, socket_escucha_io);

  // ---- Lanzar Hilos Escuchadores ----
  pthread_t thread_listener_dispatch, thread_listener_interrupt, thread_listener_io;

  t_listener_args *args_dispatch = malloc(sizeof(t_listener_args));
  args_dispatch->socket_escucha = socket_escucha_cpu_dispatch;
  args_dispatch->logger = logger;

  t_listener_args *args_interrupt = malloc(sizeof(t_listener_args));
  args_interrupt->socket_escucha = socket_escucha_cpu_interrupt;
  args_interrupt->logger = logger;

  t_listener_args *args_io = malloc(sizeof(t_listener_args));
  args_io->socket_escucha = socket_escucha_io;
  args_io->logger = logger;

  log_info(logger, "Lanzando hilos escuchadores...");
  pthread_create(&thread_listener_dispatch, NULL, listener_thread_routine, (void *)args_dispatch);
  pthread_create(&thread_listener_interrupt, NULL, listener_thread_routine, (void *)args_interrupt);
  pthread_create(&thread_listener_io, NULL, listener_thread_routine, (void *)args_io);

  // Hacemos detach para que no necesitemos hacer join explícito desde main
  // El servidor seguirá corriendo mientras estos hilos vivan.
  pthread_detach(thread_listener_dispatch);
  pthread_detach(thread_listener_interrupt);
  pthread_detach(thread_listener_io);

  log_info(logger, "Hilos escuchadores lanzados en background.");

  // Nota: Ya no cerramos los sockets de escucha aquí, los hilos los usan.
  // Se cerrarán cuando el proceso Kernel termine o implementes una señal de cierre.

  return 0; // Éxito al iniciar
}
