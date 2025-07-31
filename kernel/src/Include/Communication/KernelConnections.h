#ifndef KERNEL_CONNECTIONS_H_
#define KERNEL_CONNECTIONS_H_

#include <commons/log.h>
#include <commons/config.h>
#include <string.h>

#include "utils/Server/include/server_connection.h"
#include "utils/Client/include/client_connection.h"
#include "utils/utils.h"
#include "../kernel_config.h"
#include "KernelCommunicationProtocol.h"

typedef struct
{
  int socket_escucha;
  t_log *logger;
  // Podrías añadir aquí un puntero a la función
  // que procesará la conexión específica si varía por puerto
  // void (*procesador_conexion)(void*);
} t_listener_args;

uint8_t generate_server_connections(int *socket_cpu_dispatch, int *socket_cpu_interrupt, int *socket_io);
void *listener_thread_routine(void *arg);
int start_kernel_server(t_log *logger, t_kernel_config *config);
int create_mem_socket_lts(t_log *logger, t_kernel_config *config);
int create_mem_socket_mts(t_log *logger, t_kernel_config *config);
int create_mem_socket_exit(t_log *logger, t_kernel_config *config);
int create_mem_socket_dump(t_log *logger, t_kernel_config *config);

// Prototipos de los getters para los sockets globales
int get_cpu_dispatch_socket();
int get_cpu_interrupt_socket();
int get_io_socket();
int get_mem_socket_lts();
int get_mem_socket_mts();
int get_mem_socket_exit();
int get_mem_socket_dump();
void destroy_mem_socket(t_log *logger, int socket_mem);

#endif /* KERNEL_CONNECTIONS_H_ */