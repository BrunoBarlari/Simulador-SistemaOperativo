#include "../Include/Communication/KernelCommunicationProtocol.h"
#include "../Include/Communication/KernelMessagSerialization.h"
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>

// We need forward declarations for the t_conexion_args structure
typedef struct
{
  t_log *logger;
  int socket_conexion;
} t_conexion_args;

static volatile sig_atomic_t exit_request_received = 0;

// --- Manejador de Señales interno ---
static void signal_handler(int signum)
{
  exit_request_received = 1;
  write(STDOUT_FILENO, "\nSeñal recibida, iniciando cierre...\n", 35); // Ejemplo usando write (más seguro) NO USAR LOG
}

int setup_signal_handlers(t_log *logger)
{
  struct sigaction sa;

  // Configurar la estructura sigaction
  sa.sa_handler = signal_handler;
  sa.sa_flags = 0;
  sigemptyset(&sa.sa_mask);

  // Registrar para SIGINT (Ctrl+C)
  if (sigaction(SIGINT, &sa, NULL) == -1)
  {
    if (logger)
    {
      log_error(logger, "Error al registrar el manejador para SIGINT");
    }
    else
    {
      perror("Error sigaction(SIGINT)");
    }
    return -1;
  }

  // Registrar para SIGTERM (terminación estándar)
  if (sigaction(SIGTERM, &sa, NULL) == -1)
  {
    if (logger)
    {
      log_error(logger, "Error al registrar el manejador para SIGTERM");
    }
    else
    {
      perror("Error sigaction(SIGTERM)");
    }

    return -1;
  }

  if (logger)
  {
    log_info(logger, "Manejadores de señales SIGINT y SIGTERM registrados por el módulo signals.");
  }

  return 0;
}

void wait_for_exit_signal(void)
{
  while (!exit_request_received)
  {
    pause();
  }
}

void process_kernel_connections(void *args)
{
  t_conexion_args *conexion_args = (t_conexion_args *)args;
  t_log *logger = conexion_args->logger;
  int socket_conexion = conexion_args->socket_conexion;
  free(conexion_args);

  op_code_t op_code;

  while (socket_conexion != -1)
  {
    if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) == 0)
    {
      log_error(logger, "Error al recibir el mensaje del cliente, desconectando...");
      return;
    }

    switch (op_code)
    {
    case HANDSHAKEIO:

      char *name = deserialize_send_IoName(socket_conexion);
      log_info(logger, "Handshake de %s recibido", name);
      break;

    case HANDSHAKEDISPATCH:
      log_info(logger, "Dispatch conectado");
      break;

    case HANDSHAKEINTERRUPT:
      log_info(logger, "Interrupt conectado");
      break;

    case INIT_PROC:
      // hace algo
      // signal al semaforo de vuelta a corto plazo
      break;

    case DUMP_MEMORY:
      // hace algo
      // signal al semaforo de vuelta a corto plazo
      // t_pcb *process_to_execute = pop_from_ready_queue();
      break;

    case IO:
      // hace algo
      // signal al semaforo de vuelta a corto plazo
      // t_pcb *process_to_execute = pop_from_ready_queue();

    case EXITT:
      // hace algo
      // signal al semaforo de vuelta a corto plazo
      // trigger
      // t_pcb *process_to_execute = pop_from_ready_queue();
      break;

    default:
      log_error(logger, "Error: op_code no reconocido");
      break;
    }
  }
}