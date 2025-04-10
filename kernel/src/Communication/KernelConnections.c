#include "../Include/Communication/KernelConnections.h"

uint8_t generate_server_connections(t_log *logger, *socket_cpu_dispatch, int *socket_cpu_interrupt, int *socket_io)
{

  // CPU DISPATCH
  char *dispatch_ip = "127.0.0.1";
  char *dispatch_port = "8001";
  *socket_cpu_dispatch = create_socket_server(logger, dispatch_ip, dispatch_port);

  if (*socket_cpu_dispatch != -1)
  {
    log_info(logger, "Socket CPU Dispatch creado y escuchando en %s:%s\n", dispatch_ip, dispatch_port);
  }

  // CPU INTERRUPT
  char *interrupt_ip = "127.0.0.1";
  char *interrupt_port = "8004";

  *socket_cpu_interrupt = create_socket_server(logger, interrupt_ip, interrupt_port);

  if (*socket_cpu_interrupt != -1)
  {
    log_info(logger, "Socket CPU Interrupt creado y escuchando en %s:%s\n", interrupt_ip, interrupt_port);
  }

  // IO
  char *io_ip = "127.0.0.1";
  char *io_port = "8003";

  *socket_io = create_socket_server(logger, io_ip, io_port);

  if (*socket_io != -1)
  {
    log_info(logger, "Socket IO creado y escuchando en %s:%s\n", io_ip, io_port);
  }

  return *socket_cpu_dispatch != -1 && *socket_cpu_interrupt != -1 && *socket_io != -1;
}