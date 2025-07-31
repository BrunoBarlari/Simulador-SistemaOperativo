#ifndef IO_CONNECTIONS_LIST_H_ // Changed from CPU_CONNECTIONS_LIST_H_ to IO_CONNECTIONS_LIST_H_
#define IO_CONNECTIONS_LIST_H_ // Changed from CPU_CONNECTIONS_LIST_H_ to IO_CONNECTIONS_LIST_H_

#include <commons/log.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum
#include "../process_structure.h"
#include <commons/collections/list.h> // Changed from queue.h to list.h

typedef struct
{
    char *nombre;
    int socket;
    t_list *processes_waiting_io; // This was already t_list, ensuring it's used as such
    t_pcb *process_in_charge;

} IOs_conectados_t;

typedef struct
{
    char *nombre;  // Name of the IO device
    uint32_t time; // Time for the IO operation
    t_pcb *process; //TODO: cambiar por pid y buscar en una lista ese proceso

} io_received_t;

typedef struct
{
    char *nombre;  // Name of the IO device
    uint32_t time; // Time for the IO operation
    uint32_t pid; //TODO: cambiar por pid y buscar en una lista ese proceso

} io_pre_received_t;



typedef struct
{
    t_pcb *pcb;    // Pointer to the PCB of the process waiting for IO
    uint32_t time; // Time requested for the IO operation
} process_io_t;

void init_ios_connected_list();
bool add_pcb_to_io_wait_queue(char *io_nombre, t_pcb *pcb, uint32_t time);
bool is_io_device_connected(char *nombre);
bool io_has_waiting_processes(char *io_nombre);
bool io_has_process_executing(char *io_nombre);
process_io_t *get_first_process_from_io(char *io_nombre);
void add_io_device(char *nombre, int socket);
int get_socket_by_io(char *io_nombre);
void remove_first_process_from_io(char *io_nombre);
void change_process_executing_by_socket(char *io_nombre, int socket, t_pcb *pcb);
char *get_io_name_by_socket(int socket);
int get_amount_of_ios_connected(char *io_nombre);
bool is_io_disconnected(int socket);
void remove_process_and_io(int socket,t_log *logger);
void remove_io_from_list(int socket);
int check_if_process_waiting_list_is_null(int socket);
int check_process_in_charge_is_null(int socket);
void transfer_waiting_processes_to_next_io(int source_socket);


#endif /* IO_CONNECTIONS_LIST_H_ */ // Changed from CONNECTIONS_LIST_H_ to IO_CONNECTIONS_LIST_H_