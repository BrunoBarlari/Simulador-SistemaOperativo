#include "../Include/Communication/KernelConnections.h"
#include <pthread.h>
#include <string.h> // Required for strerror
#include <unistd.h> // Required for close
#include <stdlib.h> // Required for malloc, free

// Sockets - Changed to int and initialized
static int g_socket_cpu_dispatch = -1;
static int g_socket_cpu_interrupt = -1;
static int g_socket_io = -1;
static int lts_g_socket_mem = -1;
static int mts_g_socket_mem = -1;
static int exit_g_socket_mem = -1;
static int dump_g_socket_mem = -1;

void *listener_thread_routine(void *arg)
{
  t_listener_args *listener_args = (t_listener_args *)arg;
  int socket_escucha = listener_args->socket_escucha;
  t_log *logger = listener_args->logger;

  log_debug(logger, "Hilo escuchador iniciado para socket %d", socket_escucha);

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

      int create_result = pthread_create(&working_thread, NULL, (void *)process_kernel_connections, (void *)args_trabajador);

      if (create_result != 0)
      {
        log_error(logger, "Error al crear hilo trabajador: %s", strerror(create_result));
        free(args_trabajador);
        close(socket_conexion_cliente);
      }
      else
      {
        pthread_detach(working_thread);
        log_debug(logger, "Hilo trabajador lanzado para cliente en socket %d", socket_conexion_cliente);
      }
    }
    else
    {
      log_error(logger, "Error al esperar cliente en socket %d. Saliendo del hilo escuchador.", socket_escucha);
      break;
    }
  }

  log_debug(logger, "Hilo escuchador para socket %d finalizado.", socket_escucha);
  return NULL;
}

int start_kernel_server(t_log *logger, t_kernel_config *config)
{
  // Local variables for socket creation, then assign to globals
  int socket_escucha_cpu_dispatch_local;
  int socket_escucha_cpu_interrupt_local;
  int socket_escucha_io_local;

  if (config == NULL)
  {
    log_error(logger, "La configuración del Kernel es nula");
    return -1;
  }

  log_debug(logger, "Puertos de escucha: Dispatch(%s), Interrupt(%s), IO(%s)",
            config->PUERTO_ESCUCHA_DISPATCH, config->PUERTO_ESCUCHA_INTERRUPT, config->PUERTO_ESCUCHA_IO);

  socket_escucha_cpu_dispatch_local = create_socket_server(logger, config->IP_MEMORIA, config->PUERTO_ESCUCHA_DISPATCH);
  socket_escucha_cpu_interrupt_local = create_socket_server(logger, config->IP_MEMORIA, config->PUERTO_ESCUCHA_INTERRUPT);
  socket_escucha_io_local = create_socket_server(logger, config->IP_MEMORIA, config->PUERTO_ESCUCHA_IO);

  if (socket_escucha_cpu_dispatch_local == -1 || socket_escucha_cpu_interrupt_local == -1 || socket_escucha_io_local == -1)
  {
    log_error(logger, "Error al crear uno o más sockets de escucha.");
    if (socket_escucha_cpu_dispatch_local != -1)
      close(socket_escucha_cpu_dispatch_local);
    if (socket_escucha_cpu_interrupt_local != -1)
      close(socket_escucha_cpu_interrupt_local);
    if (socket_escucha_io_local != -1)
      close(socket_escucha_io_local);
    return -1;
  }

  // Assign to global variables
  g_socket_cpu_dispatch = socket_escucha_cpu_dispatch_local;
  g_socket_cpu_interrupt = socket_escucha_cpu_interrupt_local;
  g_socket_io = socket_escucha_io_local;

  log_debug(logger, "Sockets de escucha creados: Dispatch(%d), Interrupt(%d), IO(%d)",
            g_socket_cpu_dispatch, g_socket_cpu_interrupt, g_socket_io);

  pthread_t thread_listener_dispatch, thread_listener_interrupt, thread_listener_io;

  t_listener_args *args_dispatch = malloc(sizeof(t_listener_args));
  if (args_dispatch == NULL)
  {
    log_error(logger, "Failed to allocate memory for args_dispatch");
    return -1;
  }
  args_dispatch->socket_escucha = g_socket_cpu_dispatch;
  args_dispatch->logger = logger;

  t_listener_args *args_interrupt = malloc(sizeof(t_listener_args));
  if (args_interrupt == NULL)
  {
    log_error(logger, "Failed to allocate memory for args_interrupt");
    free(args_dispatch);
    return -1;
  }
  args_interrupt->socket_escucha = g_socket_cpu_interrupt;
  args_interrupt->logger = logger;

  t_listener_args *args_io = malloc(sizeof(t_listener_args));
  if (args_io == NULL)
  {
    log_error(logger, "Failed to allocate memory for args_io");
    free(args_dispatch);
    free(args_interrupt);
    return -1;
  }
  args_io->socket_escucha = g_socket_io;
  args_io->logger = logger;

  log_debug(logger, "Lanzando hilos escuchadores...");
  if (pthread_create(&thread_listener_dispatch, NULL, listener_thread_routine, (void *)args_dispatch) != 0)
  {
    log_error(logger, "Error creating dispatch listener thread");
    free(args_dispatch);
    free(args_interrupt);
    free(args_io);
    return -1;
  }
  if (pthread_create(&thread_listener_interrupt, NULL, listener_thread_routine, (void *)args_interrupt) != 0)
  {
    log_error(logger, "Error creating interrupt listener thread");
    free(args_dispatch);
    free(args_interrupt);
    free(args_io);
    return -1;
  }
  if (pthread_create(&thread_listener_io, NULL, listener_thread_routine, (void *)args_io) != 0)
  {
    log_error(logger, "Error creating IO listener thread");
    free(args_dispatch);
    free(args_interrupt);
    free(args_io);
    return -1;
  }

  pthread_detach(thread_listener_dispatch);
  pthread_detach(thread_listener_interrupt);
  pthread_detach(thread_listener_io);

  log_debug(logger, "Hilos escuchadores lanzados en background.");

  return 0;
}


int create_mem_socket(t_log *logger)
{
  int socket_mem_local;
  
  t_kernel_config *config = cargar_configuracion_kernel("../src/Communication/configs.config", logger);

  if (config == NULL)
  {
    log_error(logger, "La configuración del Kernel es nula");
    return -1;
  }

  log_debug(logger, "Conectando a Memoria en %s:%s", config->IP_MEMORIA, config->PUERTO_MEMORIA);

  if (create_socket_client(logger, config->IP_MEMORIA, config->PUERTO_MEMORIA, &socket_mem_local) == -1)
  {
    log_error(logger, "Error al crear el socket con Memoria.");
    return -1;
  }

 socket_mem_local;

  log_info(logger, "Conexión con Memoria establecida correctamente (socket %d)", socket_mem_local);
  destruir_configuracion_kernel(config);
  return socket_mem_local;
}

void destroy_mem_socket(t_log *logger, int socket_mem)
{
    if (socket_mem < 0)
    {
        log_warning(logger, "Intento de cerrar un socket inválido (%d)", socket_mem);
        return;
    }

    if (close(socket_mem) == -1)
    {
        log_error(logger, "Error al cerrar el socket con Memoria (fd=%d)", socket_mem);
    }
    else
    {
        log_info(logger, "Socket con Memoria cerrado correctamente (fd=%d)", socket_mem);
    }
}


int create_mem_socket_lts(t_log *logger, t_kernel_config *config)
{
  int socket_mem_local;

  if (config == NULL)
  {
    log_error(logger, "La configuración del Kernel es nula");
    return -1;
  }

  log_debug(logger, "Conectando a Memoria en %s:%s", config->IP_MEMORIA, config->PUERTO_MEMORIA);

  if (create_socket_client(logger, config->IP_MEMORIA, config->PUERTO_MEMORIA, &socket_mem_local) == -1)
  {
    log_error(logger, "Error al crear el socket con Memoria.");
    lts_g_socket_mem = -1;
    return -1;
  }

  lts_g_socket_mem = socket_mem_local;

  log_info(logger, "Conexión con Memoria establecida correctamente (socket %d)", lts_g_socket_mem);
  return lts_g_socket_mem;
}

int create_mem_socket_mts(t_log *logger, t_kernel_config *config)
{
  int socket_mem_local;

  if (config == NULL)
  {
    log_error(logger, "La configuración del Kernel es nula");
    return -1;
  }

  log_debug(logger, "Conectando a Memoria en %s:%s", config->IP_MEMORIA, config->PUERTO_MEMORIA);

  if (create_socket_client(logger, config->IP_MEMORIA, config->PUERTO_MEMORIA, &socket_mem_local) == -1)
  {
    log_error(logger, "Error al crear el socket con Memoria.");
    mts_g_socket_mem = -1;
    return -1;
  }

  mts_g_socket_mem = socket_mem_local;

  log_info(logger, "Conexión con Memoria establecida correctamente (socket %d)", mts_g_socket_mem);
  return mts_g_socket_mem;
}

int create_mem_socket_exit(t_log *logger, t_kernel_config *config)
{
  int socket_mem_local;

  if (config == NULL)
  {
    log_error(logger, "La configuración del Kernel es nula");
    return -1;
  }

  log_debug(logger, "Conectando a Memoria en %s:%s", config->IP_MEMORIA, config->PUERTO_MEMORIA);

  if (create_socket_client(logger, config->IP_MEMORIA, config->PUERTO_MEMORIA, &socket_mem_local) == -1)
  {
    log_error(logger, "Error al crear el socket con Memoria.");
    exit_g_socket_mem = -1;
    return -1;
  }

  exit_g_socket_mem = socket_mem_local;

  log_info(logger, "Conexión con Memoria establecida correctamente (socket %d)", exit_g_socket_mem);
  return exit_g_socket_mem;
}

int create_mem_socket_dump(t_log *logger, t_kernel_config *config)
{
  int socket_mem_local;

  if (config == NULL)
  {
    log_error(logger, "La configuración del Kernel es nula");
    return -1;
  }

  log_debug(logger, "Conectando a Memoria en %s:%s", config->IP_MEMORIA, config->PUERTO_MEMORIA);

  if (create_socket_client(logger, config->IP_MEMORIA, config->PUERTO_MEMORIA, &socket_mem_local) == -1)
  {
    log_error(logger, "Error al crear el socket con Memoria.");
    dump_g_socket_mem = -1;
    return -1;
  }

  dump_g_socket_mem = socket_mem_local;

  log_info(logger, "Conexión con Memoria establecida correctamente (socket %d)", dump_g_socket_mem);
  return dump_g_socket_mem;
}

// Getter functions
int get_cpu_dispatch_socket()
{
  return g_socket_cpu_dispatch;
}

int get_cpu_interrupt_socket()
{
  return g_socket_cpu_interrupt;
}

int get_io_socket()
{
  return g_socket_io;
}

int get_mem_socket_lts()
{
  return lts_g_socket_mem;
}

int get_mem_socket_mts()
{
  return mts_g_socket_mem;
}

int get_mem_socket_exit()
{
  return exit_g_socket_mem;
}

int get_mem_socket_dump()
{
  return dump_g_socket_mem;
}
