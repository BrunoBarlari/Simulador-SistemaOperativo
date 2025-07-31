#ifndef KERNEL_COMMUNICATION_PROTOCOL_H_
#define KERNEL_COMMUNICATION_PROTOCOL_H_

#include <commons/log.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <semaphore.h>
#include <stdbool.h>

#include <time.h>      // Para clock_gettime, struct timespec
#include <stdint.h>    // (opcional) Para uint64_t, uint32_t si los usás

#include "../../../../utils/src/utils/utils.h"
#include "Include/Communication/KernelMessagSerialization.h"
#include "Include/Communication/KernelConnections.h"
#include "Include/Communication/cpu_connections_list.h"
#include "Include/Communication/io_connections_list.h"
#include "Include/Planificadores/long_term_scheduler.h"
#include "Include/Planificadores/medium_term_scheduler.h"
#include "Include/state_managment.h"
#include "Include/kernel_structure.h"
#include "Include/kernel_config.h"

/**
 * @brief Procesa las conexiones entrantes del kernel
 *
 * Función principal que maneja todas las comunicaciones del kernel,
 * incluyendo handshakes con CPU, IO y memoria, así como el procesamiento
 * de syscalls y respuestas del sistema.
 *
 * @param args Argumentos de conexión que incluyen socket y logger
 */
void process_kernel_connections(void *args);
int handle_io_disconnection(int socket_conexion, t_log *logger);

#endif /* KERNEL_COMMUNICATION_PROTOCOL_H_ */