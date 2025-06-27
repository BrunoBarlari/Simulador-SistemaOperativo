#include "../Include/Communication/KernelCommunicationProtocol.h"
#include "../Include/Communication/KernelSignalHandler.h"

// ================================================================================
// FUNCIONES AUXILIARES PARA MANEJO DE HANDSHAKES
// ================================================================================

static void handle_io_handshake(int socket_conexion, t_log *logger)
{
  char *name = deserialize_send_IoName(socket_conexion);
  log_debug(logger, "Handshake de %s recibido", name);
  add_io_device(&name, socket_conexion);
}

static void handle_cpu_dispatch_handshake(int socket_conexion, t_log *logger)
{
  int cpu_id_dispatch;
  recv(socket_conexion, &cpu_id_dispatch, sizeof(uint32_t), 0);
  log_debug(logger, "Dispatch conectado");
  manage_cpu_dispatch_connection(cpu_id_dispatch, socket_conexion);
}

static void handle_cpu_interrupt_handshake(int socket_conexion, t_log *logger)
{
  int cpu_id_interrupt;
  recv(socket_conexion, &cpu_id_interrupt, sizeof(uint32_t), 0);
  log_debug(logger, "Interrupt conectado");
  manage_cpu_interrupt_connection(cpu_id_interrupt, socket_conexion);
}

// ================================================================================
// FUNCIONES AUXILIARES PARA MANEJO DE SYSCALLS
// ================================================================================

static void handle_sys_init_proc(int socket_conexion, t_kernel_config *config, t_log *logger)
{
  t_process_recv *process_recv = deserialize_process_recv(socket_conexion);
  log_info(logger, "## (%d) - Solicitó syscall: <INIT_PROC>", process_recv->pid);
  create_pcb(process_recv->pseudocode, process_recv->process_size, config, logger);
}

static void handle_sys_dump_memory(int socket_conexion, t_log *logger)
{
  // TODO: Implementar cuando se defina la estructura process_recv
  // t_process_recv *process_recv = deserialize_process_recv(socket_conexion);
  // log_info(logger, "## (%d) - Solicitó syscall: <DUMP_MEMORY>", process_recv->pid);
  // t_pcb *process = obtain_process_by_id(process_recv->pid);
  // transition_state(process, BLOCKED, logger);
  // trigger_sts_post();
}

static void handle_sys_dump_memory_ok(int socket_conexion, t_log *logger)
{
  // TODO: Implementar cuando se defina la estructura
  // t_process_recv *process_recv = deserialize_process_recv(socket_conexion);
  // t_pcb *process = obtain_process_by_id(process_recv->pid);
  // transition_state(process, READY, logger);
  // trigger_sts_post();
}

static void handle_sys_dump_memory_bad(int socket_conexion, t_log *logger)
{
  // TODO: Implementar cuando se defina la estructura
  // t_process_recv *process_recv = deserialize_process_recv(socket_conexion);
  // t_pcb *process = obtain_process_by_id(process_recv->pid);
  // transition_state(process, EXIT, logger);
}

static void handle_answer_space(int socket_conexion, t_log *logger)
{
  bool is_space_available;

  printf("[DEBUG] Kernel procesando ANSWER_SPACE - Iniciando recepción\n");

  // is_space_available = deserialize_recv_ask_for_space(socket_conexion);

  is_space_available = true; // Simulación de respuesta de memoria, reemplazar con lógica real

  printf("[DEBUG] Kernel recibiendo respuesta: is_space_available=%s\n",
         is_space_available ? "true" : "false");

  if (is_space_available)
  {
    set_global_memory_space(true);
    log_info(logger, "[KERNEL] Respuesta de memoria: OK - Espacio disponible");
  }
  else
  {
    set_global_memory_space(false);
    log_info(logger, "[KERNEL] Respuesta de memoria: NO OK - Sin espacio disponible");
  }

  printf("[DEBUG] Kernel procesamiento de ANSWER_SPACE completado\n");
}

static void handle_sys_io(int socket_conexion, t_log *logger)
{
  // TODO: Implementar lógica de IO
  // char *io_nombre = deserialize_io_request(socket_conexion);
  // if (is_io_device_connected(io_nombre))
  // {
  //     // Enviar PID y tiempo al dispositivo IO
  //     // transition_state(process, BLOCKED, logger);
  // }
  // else
  // {
  //     // transition_state(process, EXIT, logger);
  // }
  trigger_sts_post();
}

static void handle_io_finished_ok(int socket_conexion, t_log *logger)
{
  // TODO: Implementar cuando se definan las estructuras
  // char *io_nombre = deserialize_io_response(socket_conexion);
  // remove_first_process_from_io(io_nombre);
  // if (io_has_waiting_processes(io_nombre))
  // {
  //     t_pcb *next_process = get_first_process_from_io(io_nombre);
  //     // Enviar próximo proceso al IO
  // }
  trigger_sts_post();
}

static void handle_io_finished_bad(int socket_conexion, t_log *logger)
{
  // TODO: Implementar manejo de errores de IO
  // Transicionar procesos afectados a EXIT
}

static void handle_sys_exit(int socket_conexion, int mem_socket, t_log *logger)
{
  // TODO: Implementar cuando se defina la estructura
  // t_process_recv *process_recv = deserialize_process_recv(socket_conexion);
  // log_info(logger, "## (%d) - Solicitó syscall: <EXIT>", process_recv->pid);
  // serialize_send_process(process_recv->pid, process_recv->pc, SYS_EXIT, mem_socket);
  // trigger_sts_post();
}

static void handle_memory_ended_process(int socket_conexion, t_log *logger)
{
  // TODO: Implementar cuando se definen las estructuras
  // t_pcb *process_to_destroy = deserialize_ended_process(socket_conexion);
  // destroy_pcb(process_to_destroy, logger);
  // print_pcb_metrics(process_to_destroy, logger);
  // post_sem_memory_free();
}

// ================================================================================
// FUNCIÓN PRINCIPAL DE PROCESAMIENTO DE CONEXIONES
// ================================================================================

static bool receive_op_code(int socket_conexion, op_code_t *op_code, t_log *logger)
{
  if (recv(socket_conexion, op_code, sizeof(op_code_t), 0) == 0)
  {
    log_error(logger, "Error al recibir el mensaje del cliente, desconectando...");
    return false;
  }
  return true;
}

static void process_message_by_opcode(op_code_t op_code, int socket_conexion,
                                      t_kernel_config *config, t_log *logger)
{
  int mem_socket = get_mem_socket();

  switch (op_code)
  {
  case HANDSHAKEIO:
    handle_io_handshake(socket_conexion, logger);
    break;

  case HANDSHAKEDISPATCH:
    handle_cpu_dispatch_handshake(socket_conexion, logger);
    break;

  case HANDSHAKEINTERRUPT:
    handle_cpu_interrupt_handshake(socket_conexion, logger);
    break;

  case SYS_INIT_PROC:
    handle_sys_init_proc(socket_conexion, config, logger);
    break;

  case SYS_DUMP_MEMORY:
    handle_sys_dump_memory(socket_conexion, logger);
    break;

  case SYS_DUMP_MEMORY_OK:
    handle_sys_dump_memory_ok(socket_conexion, logger);
    break;

  case SYS_DUMP_MEMORY_BAD:
    handle_sys_dump_memory_bad(socket_conexion, logger);
    break;

  case ANSWER_SPACE:
    handle_answer_space(socket_conexion, logger);
    break;

  case SYS_IO:
    handle_sys_io(socket_conexion, logger);
    break;

  case IO_FINISHED_OK:
    handle_io_finished_ok(socket_conexion, logger);
    break;

  case IO_FINISHED_BAD:
    handle_io_finished_bad(socket_conexion, logger);
    break;

  case SYS_EXIT:
    handle_sys_exit(socket_conexion, mem_socket, logger);
    break;

  case MEMORY_ENDED_PROCESS:
    handle_memory_ended_process(socket_conexion, logger);
    break;

  default:
    log_error(logger, "Error: op_code no reconocido (%d)", op_code);
    break;
  }
}

void process_kernel_connections(void *args)
{
  t_conexion_args *conexion_args = (t_conexion_args *)args;
  t_log *logger = conexion_args->logger;
  int socket_conexion = conexion_args->socket_conexion;
  t_kernel_config *config = NULL; // TODO: Obtener config de args si es necesario

  free(conexion_args);

  op_code_t op_code;

  while (socket_conexion != -1 && !is_exit_requested())
  {
    if (!receive_op_code(socket_conexion, &op_code, logger))
    {
      break;
    }

    process_message_by_opcode(op_code, socket_conexion, config, logger);
  }

  log_debug(logger, "Finalizando procesamiento de conexiones");
}