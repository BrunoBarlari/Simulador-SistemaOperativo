#include "../Include/Communication/KernelCommunicationProtocol.h"
#include "../Include/Communication/KernelSignalHandler.h"

// ================================================================================
// FUNCIONES AUXILIARES PARA MANEJO DE HANDSHAKES
// ================================================================================

static void handle_io_handshake(int socket_conexion, t_log *logger)
{
  char *name = deserialize_send_IoName(socket_conexion);
  log_debug(logger, "Handshake de %s recibido", name);
  add_io_device(name, socket_conexion);
}

static void handle_cpu_dispatch_handshake(int socket_conexion, t_log *logger)
{
  int cpu_id_dispatch;
  recv(socket_conexion, &cpu_id_dispatch, sizeof(uint32_t), 0);
  log_debug(logger, "Dispatch conectado");
  manage_cpu_dispatch_connection(cpu_id_dispatch, socket_conexion);
  post_free_cpus();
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
  if (!process_recv)
  {
    log_error(logger, "Error al deserializar process_recv");
    return;
  }

  log_info(logger, "## (%d) - Solicitó syscall: <INIT_PROC>", process_recv->pid);
  create_pcb(process_recv->pseudocode, process_recv->process_size, config, logger);

  // Liberar memoria del mensaje
  free_process_recv(process_recv);
}

static void handle_sys_dump_memory(int socket_conexion, t_log *logger)
{
  // TODO: Implementar cuando se defina la estructura process_recv
  uint32_t pid;
  uint32_t pc;
  struct timespec actual;
  recv(socket_conexion, &pid, sizeof(uint32_t), 0);
  recv(socket_conexion, &pc, sizeof(uint32_t), 0);

  // Actualizar el PC del proceso
  t_pcb *process = find_process_by_pid(pid);
  process->pc = pc;
  log_info(logger, "## (%d) - Solicitó syscall: <DUMP_MEMORY>", process->pid);
  transition_state(process, BLOCKED, logger);
  remove_from_exec_queue_by_pid(pid);
  add_to_blocked_queue(process);
  clock_gettime(CLOCK_REALTIME, &actual);
  process->last_real_burst = resta_timespec_ms_u32(&process->cpu_init_time, &actual); // TODO: Revisar
  calculate_next_burst(process);

  liberar_process_in_charge_por_socket_dispatch(socket_conexion);
  trigger_sts_post();
  post_free_cpus();

  // send a memoria el pid
 
  serialize_pid(DUMP_MEMORY, pid, get_mem_socket_dump());
 

  uint32_t answer;
 
  if (recv(get_mem_socket_dump(), &answer, sizeof(uint32_t), 0) == 0)
  {
    
    transition_state(process, EXIT, logger);
    remove_from_blocked_queue_by_pid(pid);
    add_to_exit_queue(process, logger);
  }
  
  if(process->suspension_timer_accepted==1){
    wait_waited_for_mts();
  }
  
  
  if (process->state == BLOCKED)
  {
    
    transition_state(process, READY, logger);
    remove_from_blocked_queue_by_pid(pid);
    add_to_ready_queue(process);
    trigger_sts_post();
    post_ready_queue_updated();
    post_free_cpus();
  }
  else if (process->state == SUSP_BLOCKED)
  {
  
    transition_state(process, SUSP_READY, logger);
    remove_from_susp_blocked_queue_by_pid(pid);
    add_to_susp_ready_queue(process);
    trigger_sts_post();
    post_free_cpus();
  }
  trigger_sts_post();
  post_free_cpus();
}

static void handle_sys_io(int socket_conexion, t_log *logger)
{
  struct timespec actual;
  uint32_t pc;
  io_pre_received_t *io = deserialize_io_request(socket_conexion);
  if (!io)
  {
    log_error(logger, "Error al deserializar io_request en handle_sys_io");
    return;
  }

  recv(socket_conexion, &pc, sizeof(uint32_t), 0);
  // Timpo final de cpu

  char *io_nombre = io->nombre;
  uint32_t time = io->time;
  t_pcb *process = find_process_by_pid(io->pid);

  if (!process)
  {
    log_error(logger, "Proceso PID: %d no encontrado para IO", io->pid);
    free_io_pre_received(io);
    return;
  }

  process->pc = pc; // Actualizar el PC del proceso

  log_info(logger, "## (%d) - Solicitó syscall: <IO>", process->pid);
  // clock_gettime(CLOCK_MONOTONIC, &actual);
  clock_gettime(CLOCK_REALTIME, &actual);

  process->last_real_burst = resta_timespec_ms_u32(&process->cpu_init_time, &actual); // TODO: Revisar

  log_debug(logger, "El proceso ID: %d se fue a cpu y se tomó la hora de llegada a las %ld.%09ld segundos\n", process->pid, actual.tv_sec, actual.tv_nsec);
 
  calculate_next_burst(process);



 
  if (is_io_device_connected(io_nombre))
  {
    
    transition_state(process, BLOCKED, logger);
    remove_from_exec_queue_by_pid(process->pid);
    add_to_blocked_queue(process);
    log_info(logger, "Motivo de Bloqueo: '## (%i) - Bloqueado por IO: %s'", process->pid, io_nombre);

    if (io_has_process_executing(io_nombre))
    {
    
      add_pcb_to_io_wait_queue(io_nombre, process, time);
    }

    else
    {

      int socket = get_socket_by_io(io_nombre);
      if (socket != -1)
      {
        change_process_executing_by_socket(io_nombre, socket, process);

        serialize_io_time(time, process->pid, IO_MODULE, socket);
      }
      else
      {
        log_error("handle_sys_io: Socket no encontrado para el dispositivo IO: %s", io_nombre);
      }
    }
  }
  else
  {
   
    transition_state(process, EXIT, logger);
    remove_from_exec_queue_by_pid(process->pid);
    add_to_exit_queue(process, logger);
    trigger_sts_post();
    post_free_cpus();
  }

  // Liberar memoria del mensaje IO
  free_io_pre_received(io);

  liberar_process_in_charge_por_socket_dispatch(socket_conexion);
  trigger_sts_post();
  post_free_cpus();
}

static void handle_io_finished_ok(int socket_conexion, t_log *logger)
{
  io_pre_received_t *io = deserialize_io_request(socket_conexion);
  if (!io)
  {
    log_error(logger, "Error al deserializar io_request");
    return;
  }

  t_pcb *process = find_process_by_pid(io->pid);
  change_process_executing_by_socket(io->nombre, socket_conexion, NULL);

  if (io_has_waiting_processes(io->nombre))
  {

    int socket = get_socket_by_io(io->nombre);
    process_io_t *next_process = get_first_process_from_io(io->nombre);
    if (socket_conexion != -1)
    {

      change_process_executing_by_socket(io->nombre, socket_conexion, next_process->pcb);
      remove_first_process_from_io(io->nombre);

      serialize_io_time(next_process->time, next_process->pcb->pid, IO_MODULE, socket_conexion);
    }
  }
  else
  {
  }

  if(process->suspension_timer_accepted==1){
    wait_waited_for_mts();
  }

  if (process && process->state == BLOCKED)
  {

    log_info(logger, "## (%i) finalizó IO y pasa a READY", process->pid);
    transition_state(process, READY, logger);
    remove_from_blocked_queue_by_pid(io->pid);
    add_to_ready_queue(process);
    trigger_sts_post();
    post_ready_queue_updated();
  }

   if (process && process->state == SUSP_BLOCKED)
  {

    log_info(logger, "## (%i) finalizó IO y pasa a SUSP_READY", process->pid);
    transition_state(process, SUSP_READY, logger);
    remove_from_susp_blocked_queue_by_pid(io->pid);
    add_to_susp_ready_queue(process);
    trigger_sts_post();
  }

  // Liberar memoria del mensaje IO
  free_io_pre_received(io);
}

static void handle_sys_exit(int socket_conexion, int mem_socket, t_log *logger)
{

  uint32_t pid;
  recv(socket_conexion, &pid, sizeof(uint32_t), 0);
  t_pcb *process = find_process_by_pid(pid);

  transition_state(process, EXIT, logger);
  remove_from_exec_queue_by_pid(pid);
  add_to_exit_queue(process, logger);
  liberar_process_in_charge_por_socket_dispatch(socket_conexion);



  
  trigger_sts_post(); // VER SI ESTE VA
  post_free_cpus();
  log_debug(logger, "## (%d) - Solicitó syscall: <EXIT>", pid);

  // ESta dentro de add_to_exit_queue, chequear que funque
  // serialize_pid(EXIT_INSTRUCTION, pid, get_mem_socket());

  // uint32_t answer;
  // if (recv(get_mem_socket(), &answer, sizeof(uint32_t), 0) == 0)
  // {
  //   log_debug(logger, "Hubo un error con la respuesta de memoria al finalizar proceso");
  // }
  // else
  // {
  //   print_pcb_metrics(process, logger);
  //   remove_process_by_pid(pid, logger);
  //   trigger_lts_post();
  //   post_sem_memory_free();
  // }
}

static void handle_desalojo(int socket_conexion, t_log *logger)
{
  uint32_t pid;
  uint32_t pc;
  struct timespec actual;

  // Recibir PID y PC del proceso desalojado
  if (recv(socket_conexion, &pid, sizeof(uint32_t), 0) <= 0)
  {
    log_error(logger, "Error al recibir PID del proceso desalojado");
    return;
  }

  if (recv(socket_conexion, &pc, sizeof(uint32_t), 0) <= 0)
  {
    log_error(logger, "Error al recibir PC del proceso desalojado");
    return;
  }

  // Buscar el proceso desalojado
  t_pcb *process = find_process_by_pid(pid);
  if (process == NULL)
  {
    log_error(logger, "Proceso PID: %d no encontrado para desalojo", pid);
    return;
  }

  // Actualizar el PC del proceso
  process->pc = pc;

  clock_gettime(CLOCK_REALTIME, &actual);

  process->last_real_burst = resta_timespec_ms_u32(&process->cpu_init_time, &actual);

  calculate_next_burst(process);

  // Cambiar el estado del proceso a READY
  transition_state(process, READY, logger);
  remove_from_exec_queue_by_pid(pid);
  add_to_ready_queue(process);

  // Liberar la CPU que estaba ejecutando este proceso
  liberar_process_in_charge_por_socket_dispatch(socket_conexion);
  // post_free_cpus();

  // Activar el semáforo para indicar que el desalojo se completó
  post_cpu_preemption_completed();

  log_debug(logger, "## (%d) - Proceso desalojado correctamente. PC actualizado a: %d", pid, pc);

  // Notificar al STS que puede continuar
 // trigger_sts_post(); // checkear si este va
  //post_ready_queue_updated();
}

// ================================================================================
// FUNCIÓN PRINCIPAL DE PROCESAMIENTO DE CONEXIONES
// ================================================================================

static bool receive_op_code(int socket_conexion, op_code_t *op_code, t_log *logger)
{
  if (recv(socket_conexion, op_code, sizeof(op_code_t), 0) == 0)
  {
    log_error(logger, "Error al recibir el mensaje del cliente, desconectando en el socket %d...", socket_conexion);
    // meter un if y checkear si el socket que se desconectó es de una io y si no queda otra instancia de esa io liberar todos los proceso y si no mandarle los proceso a la siguiente instancia

    handle_io_disconnection(socket_conexion, logger);

    // wait();

    return false;
  }
  return true;
}

int handle_io_disconnection(int socket_conexion, t_log *logger)
{
  if (is_io_disconnected(socket_conexion))
  {
    const char *nombre_original = get_io_name_by_socket(socket_conexion);
    char *io_nombre = malloc(strlen(nombre_original) + 1); // +1 para el '\0'
    strcpy(io_nombre, nombre_original);
    remove_process_and_io(socket_conexion, logger);
    free(io_nombre);
  }
}

static void process_message_by_opcode(op_code_t op_code, int socket_conexion,
                                      t_kernel_config *config, t_log *logger)
{
  int mem_socket = get_mem_socket_exit();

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

  case SYS_IO:
    handle_sys_io(socket_conexion, logger);
    break;

  case IO_FINISHED_OK:
    handle_io_finished_ok(socket_conexion, logger);
    break;

  case SYS_EXIT:
    handle_sys_exit(socket_conexion, mem_socket, logger);
    break;

  case DESALOJO:
    handle_desalojo(socket_conexion, logger);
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
  t_kernel_config *config = cargar_configuracion_kernel("../src/Communication/configs.config", logger);
  ; // TODO: Obtener config de args si es necesario

  free(conexion_args);

  op_code_t op_code;

  while (socket_conexion != -1 && !is_exit_requested())
  {
    if (!receive_op_code(socket_conexion, &op_code, logger))
    {
      break;
    }
    // receive_op_code(socket_conexion, &op_code, logger);

    process_message_by_opcode(op_code, socket_conexion, config, logger);
  }

  log_debug(logger, "Finalizando procesamiento de conexiones");
}