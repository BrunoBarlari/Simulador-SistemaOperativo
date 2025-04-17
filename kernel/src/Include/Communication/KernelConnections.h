#ifndef KERNELCONNECTIONS_H_
#include "utils/Server/include/server_connection.h"
#include "./Include/Communication/KernelCommunicationProtocol.h"
#include <commons/config.h>
#include "utils/Client/include/client_connection.h"
#include "utils/utils.h"
#include "../kernel_config.h"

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
int create_mem_socket(t_log *logger, t_kernel_config *config);
#endif