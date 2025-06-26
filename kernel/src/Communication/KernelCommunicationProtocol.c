#include "../Include/Communication/KernelCommunicationProtocol.h"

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
    log_debug(logger, "Manejadores de señales SIGINT y SIGTERM registrados por el módulo signals.");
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
  int mem_socket = get_mem_socket();
  int socket_cpu_dispatch = get_cpu_dispatch_socket();
  int socket_cpu_interrupt = get_cpu_interrupt_socket();
  int socket_io = get_io_socket();
  t_kernel_config *config;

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
      log_debug(logger, "Handshake de %s recibido", name);
      add_io_device(&name, socket_conexion);
      break;

    case HANDSHAKEDISPATCH:
      int cpu_id_dispatch; // TODO: CHECKEAR ESTO
      recv(socket_conexion, &cpu_id_dispatch, sizeof(uint32_t), 0);
      log_debug(logger, "Dispatch conectado");
      manage_cpu_dispatch_connection(cpu_id_dispatch, socket_conexion);
      break;

    case HANDSHAKEINTERRUPT:
      int cpu_id_interrupt;
      recv(socket_conexion, &cpu_id_interrupt, sizeof(uint32_t), 0);
      log_debug(logger, "Interrupt conectado");
      manage_cpu_interrupt_connection(cpu_id_interrupt, socket_conexion);
      break;

    case SYS_INIT_PROC:
      t_process_recv *process_recv = deserialize_process_recv(socket_conexion);
      log_info(logger, "## (%d) - Solicitó syscall: <INIT_PROC>", process_recv->pid); // pedirle a cpu que nos mande el pid del proceso que solicitó la syscall
      create_pcb(process_recv->pseudocode, process_recv->process_size, config, logger);
      // no activamos el sts porque dice que no implica un cambio de estado y sigue ejecutando el proceso
      break;

    case SYS_DUMP_MEMORY:
      // pedirle a cpu que nos mande el pid del proceso que solicitó la syscall
      // log_info(logger, "## (%d) - Solicitó syscall: <DUMP_MEMORY>", process_recv->pid);
      // t_pcb *process = obtain_process_by_id(process_recv->pid); // Cambiar id por process_recv->pid
      // transition_state(process, BLOCKED, logger);
      // trigger_sts_post();
      // wait hasta que memoria nos responda

      break;

    case SYS_DUMP_MEMORY_OK:
      // pedirle a memoria que nos mande el pid del proceso que solicitó la syscall
      // t_pcb *process = obtain_process_by_id(process_recv->pid); // Cambiar id por process_recv->pid
      // transition_state(process, READY, logger);
      // trigger_sts_post();
      break;

    case SYS_DUMP_MEMORY_BAD:
      // pedirle a memoria que nos mande el pid del proceso que solicitó la syscall
      // t_pcb *process = obtain_process_by_id(process_recv->pid); // Cambiar id por process_recv->pid
      // transition_state(process, EXIT, logger);
      break;

    case ANSWER_SPACE:
      // Memoria envía: [op_code_t: ANSWER_SPACE] + [bool: answer]
      // El op_code ya fue leído en el bucle principal, pero memoria lo envía de nuevo
      // Necesitamos leer el op_code que memoria envía y luego el bool
      op_code_t received_op_code;
      bool hay_espacio;
      
      printf("[DEBUG] Kernel procesando ANSWER_SPACE - Iniciando recepción\n");
      
      // Leer el op_code que memoria envía (debe ser ANSWER_SPACE)
      if (recv(socket_conexion, &received_op_code, sizeof(op_code_t), 0) <= 0) {
          log_error(logger, "Error al recibir op_code de respuesta de memoria");
          printf("[DEBUG] Kernel error: no se pudo recibir op_code de memoria\n");
          return;
      }
      
      printf("[DEBUG] Kernel recibió op_code de memoria: %d (0x%x)\n", received_op_code, received_op_code);
      
      // Leer el bool de respuesta
      if (recv(socket_conexion, &hay_espacio, sizeof(bool), 0) <= 0) {
          log_error(logger, "Error al recibir respuesta bool de memoria");
          printf("[DEBUG] Kernel error: no se pudo recibir bool de memoria\n");
          return;
      }
      
      // Log para verificación
      printf("[DEBUG] Kernel recibiendo respuesta: op_code=%d, hay_espacio=%s\n", 
             received_op_code, hay_espacio ? "true" : "false");
      
      if (hay_espacio)
      {
        set_global_memory_space(true);
        log_info(logger, "[KERNEL] Respuesta de memoria: OK - Espacio disponible");
      }
      else
      {
        set_global_memory_space(false);
        log_info(logger, "[KERNEL] Respuesta de memoria: NO OK - Sin espacio disponible");
      }

      post_sem_memory_space();
      printf("[DEBUG] Kernel procesamiento de ANSWER_SPACE completado\n");
      break;

    case SYS_IO:
      // io_nombre = deserializar el mensaje para que nos de el nombre del io y el tiempo (y capaz nos pueden mandar el proceso en si)

      /*     if (is_io_device_connected(io_nombre))
            {
              // le mando a ese IO el PID y el tiempo
              transicionar al estado blocked;
            }
            else
            {
               transicionar al estado exit;
            }
      */
      // se bloquea el proceso
      trigger_sts_post();

    case IO_FINISHED_OK:
      // recibir el nombre de dicha IO
      /* remove_first_process_from_io(io_nombre);
       io_has_waiting_processes(io_nombre);
       t_pcb *process = get_first_process_from_io(io_nombre);
       // send(el proximo proceso al io)
     */
      trigger_sts_post();
    case IO_FINISHED_BAD:
      // paso el proceso que estaba aca a exit y si hay procesos encolados y no hay mas instancias disponibles los paso a exit tmb

    case SYS_EXIT:
      // recibir el pid por parte de cpu, no hacer el pop
      // t_pcb *process_recv = obtain_process_by_id(process_recv->pid); // Cambiar id por process_recv->pid
      // trigger_sts_post();
      // log_info(logger, "## (%d) - Solicitó syscall: <EXIT>", process_recv->pid);
      // serialize_send_process(process_recv->pid, process_recv->pc, SYS_EXIT, mem_socket);
      break;

    case MEMORY_ENDED_PROCESS:
      // que memoria nos devuelva el pcb que tenemos que destruir
      // destroy_pcb(process_to_destroy, logger);
      // print_pcb_metrics(process_to_destroy, logger);
      // // trigger_lts_post(); creo que no hace falta
      // post_sem_memory_free();
      break;

    default:
      log_error(logger, "Error: op_code no reconocido");
      break;
    }
  }
}