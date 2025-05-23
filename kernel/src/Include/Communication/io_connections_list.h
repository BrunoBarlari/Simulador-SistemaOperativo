#ifndef IO_CONNECTIONS_LIST_H_ // Changed from CPU_CONNECTIONS_LIST_H_ to IO_CONNECTIONS_LIST_H_
#define IO_CONNECTIONS_LIST_H_ // Changed from CPU_CONNECTIONS_LIST_H_ to IO_CONNECTIONS_LIST_H_

#include <commons/log.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum
#include "Include/process_structure.h"
#include <commons/collections/list.h> // Changed from queue.h to list.h

typedef struct
{
    char *nombre;
    int socket;
    t_list *processes_waiting_io; // This was already t_list, ensuring it's used as such
    t_pcb *process_in_charge;

} IOs_conectados_t;

void init_ios_connected_list();
bool add_pcb_to_io_wait_queue(char *io_nombre, t_pcb *pcb);
bool is_io_device_connected(char *nombre);
bool io_has_waiting_processes(char *io_nombre);
void add_io_device(char *nombre, int socket);

#endif /* IO_CONNECTIONS_LIST_H_ */ // Changed from CONNECTIONS_LIST_H_ to IO_CONNECTIONS_LIST_H_