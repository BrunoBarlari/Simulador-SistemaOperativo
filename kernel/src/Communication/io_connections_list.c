#include "../Include/Communication/io_connections_list.h" // Corrected include
#include "../Include/state_managment.h"                   // Para transition_state
#include <stdlib.h>                                       // Para malloc
#include <string.h>                                       // Para strdup, strcmp
#include <stdbool.h>                                      // Para bool
#include <commons/collections/list.h>                     // Para t_list y funciones de lista

static t_list *ios_connected_list = NULL; // Lista global de IOs conectados. Se almacenan punteros a IOs_conectados_t.

// Funcion para inicializar la lista de IOs conectados. Debe llamarse antes de usar otras funciones.
void init_ios_connected_list()
{
    if (ios_connected_list == NULL)
    {
        ios_connected_list = list_create();
    }
}

// Agrega un nuevo dispositivo IO a la lista.
// Nota: El 'nombre' se duplica, por lo que el вызывающий puede liberar su copia.
void add_io_device(char *nombre, int socket)
{
    if (ios_connected_list == NULL)
    {
        // Opcional: inicializar automaticamente o registrar un error si no se llamo a init_ios_connected_list.
        // Por ahora, se asume que init_ios_connected_list fue llamada.
        // Considerar loggear un error aqui si es NULL.
        return;
    }

    IOs_conectados_t *new_io_device = malloc(sizeof(IOs_conectados_t));
    if (new_io_device == NULL)
    {
        perror("Fallo al asignar memoria para nuevo dispositivo IO");
        return;
    }

    new_io_device->nombre = strdup(nombre);

    if (new_io_device->nombre == NULL && nombre != NULL)
    { // strdup puede fallar
        perror("Fallo al duplicar nombre para dispositivo IO");
        free(new_io_device);
        return;
    }
    new_io_device->socket = socket;
    new_io_device->processes_waiting_io = list_create();
    new_io_device->process_in_charge = NULL;

    list_add(ios_connected_list, new_io_device);

    if (io_has_waiting_processes(nombre))
    {
        process_io_t *next_process = get_first_process_from_io(nombre);
        change_process_executing_by_socket(nombre, socket, next_process->pcb);
        remove_first_process_from_io(nombre);
        serialize_io_time(next_process->time, next_process->pcb->pid, IO_MODULE, socket);
    }
}

// Remove first element from processes list
void remove_first_process_from_io(char *io_nombre)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (strcmp(io_device->nombre, io_nombre) == 0)
        {
            if (io_device->processes_waiting_io != NULL && !list_is_empty(io_device->processes_waiting_io))
            {
                process_io_t *pcb = list_remove(io_device->processes_waiting_io, 0);
                free(pcb); // Liberar el PCB si ya no se necesita
            }
            return; // Se removio el primer proceso de la lista de espera del dispositivo IO
        }
    }
}

void remove_io_from_list(int socket)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (io_device->socket == socket)
        {
            // Liberar memoria del nombre y del dispositivo IO
            free(io_device->nombre);
            list_destroy_and_destroy_elements(io_device->processes_waiting_io, free);
            //free(io_device);
            list_remove_and_destroy_element(ios_connected_list, i, free);
            
            return; // Dispositivo IO removido
        }
    }
}

process_io_t *get_first_process_from_io(char *io_nombre)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return NULL; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (strcmp(io_device->nombre, io_nombre) == 0)
        {
            if (io_device->processes_waiting_io != NULL && !list_is_empty(io_device->processes_waiting_io))
            {
                return (process_io_t *)list_get(io_device->processes_waiting_io, 0); // Retorna el primer PCB de la lista
            }
            return NULL; // No hay procesos esperando en este dispositivo IO
        }
    }
    return NULL; // Dispositivo IO no encontrado
}

// Verifica si un dispositivo IO con el nombre dado esta en la lista.
bool is_io_device_connected(char *nombre)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return false;
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        printf("Comparando IO: %s Tamaño: %d con %s Tamaño: %d\n", io_device->nombre, strlen(io_device->nombre), nombre, strlen(nombre)); // Debugging line
        if (strcmp(io_device->nombre, nombre) == 0)
        {
            return true;
        }
    }
    return false;
}

// Agrega un PCB a la lista de espera del primer dispositivo IO encontrado con el nombre dado.
// Retorna true si el PCB fue agregado, false si el dispositivo IO no se encontro.
bool add_pcb_to_io_wait_queue(char *io_nombre, t_pcb *pcb, uint32_t time)
{

    process_io_t *process = malloc(sizeof(process_io_t));

    process->pcb = pcb;
    process->time = time;

    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return false;
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (strcmp(io_device->nombre, io_nombre) == 0)
        {
            if (io_device->processes_waiting_io != NULL)
            {
                list_add(io_device->processes_waiting_io, process);
                return true;
            }
            return false; // La lista de espera del dispositivo no esta inicializada (no deberia pasar si se usa add_io_device)
        }
    }
    return false; // Dispositivo IO no encontrado
}

// Verifica si todos los dispositivos IO con el nombre dado tienen procesos ejecutándose
bool io_has_process_executing(char *io_nombre)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return false; // No hay dispositivos IO conectados
    }

    bool found_any_device = false;

    // Iterar por todos los dispositivos IO conectados
    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);

        // Solo considerar dispositivos con el nombre especificado
        if (strcmp(io_device->nombre, io_nombre) == 0)
        {
            found_any_device = true;

            // Si algún dispositivo IO con este nombre no tiene procesos esperando O no tiene proceso en ejecución, retornar false
            if (io_device->processes_waiting_io == NULL ||
                list_is_empty(io_device->processes_waiting_io) ||
                io_device->process_in_charge == NULL)
            {
                return false;
            }
        }
    }

    // Si no se encontró ningún dispositivo con ese nombre, retornar false
    if (!found_any_device)
    {
        return false;
    }

    return true; // Todos los dispositivos IO con ese nombre tienen procesos ejecutándose
}

int get_socket_by_io(char *io_nombre)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return -1; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (strcmp(io_device->nombre, io_nombre) == 0 && io_device->process_in_charge == NULL)
        {
            return io_device->socket; // Retorna el socket del dispositivo IO disponible
        }
    }
    return -1; // Dispositivo IO no encontrado o todos están ocupados
}

// TODO:  Nota: Faltarian funciones para remover dispositivos IO y para liberar la memoria

bool io_has_waiting_processes(char *io_nombre)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return false; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (strcmp(io_device->nombre, io_nombre) == 0)
        {
            if (io_device->processes_waiting_io != NULL && !list_is_empty(io_device->processes_waiting_io))
            {
                return true; // Hay procesos esperando en este dispositivo IO
            }
            return false; // El dispositivo existe pero no tiene procesos esperando
        }
    }
    return false; // Dispositivo IO no encontrado
}

void change_process_executing_by_socket(char *io_nombre, int socket, t_pcb *process)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (strcmp(io_device->nombre, io_nombre) == 0 && io_device->socket == socket)
        {
            io_device->process_in_charge = process; // Cambia el proceso en ejecución del dispositivo IO
            return;
        }
    }
}

bool is_io_disconnected(int socket)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return false; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (io_device->socket == socket)
        {
            return true; // El dispositivo IO con el socket especificado está conectado
        }
    }
    return false; // No se encontró un dispositivo IO con ese socket
}

int get_amount_of_ios_connected(char *io_nombre)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return 0; // No hay dispositivos IO conectados
    }

    int count = 0;

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (strcmp(io_device->nombre, io_nombre) == 0)
        {
            count++;
        }
    }
    return count;
}

char *get_io_name_by_socket(int socket)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return NULL; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (io_device->socket == socket)
        {
            return io_device->nombre; // Retorna el nombre del dispositivo IO asociado al socket
        }
    }
    return NULL; // No se encontró un dispositivo IO con ese socket
}

void remove_process_and_io(int socket,t_log *logger)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return; // No hay dispositivos IO conectados
    }

    // Buscar el dispositivo IO por socket
    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (io_device->socket == socket)
        {
            // Crear un logger temporal para las transiciones de estado
          

            // PASO 1: Transferir procesos en espera al próximo IO con mismo nombre ANTES de eliminar
            transfer_waiting_processes_to_next_io(socket);

            // PASO 2: Cambiar el estado del proceso en ejecución (process_in_charge) a EXIT
            if (io_device->process_in_charge != NULL)
            {
                transition_state(io_device->process_in_charge, EXIT, logger);
                add_to_exit_queue(io_device->process_in_charge,logger);
                io_device->process_in_charge = NULL;
            }

            // PASO 3: Cambiar el estado de todos los procesos esperando (processes_waiting_io) a EXIT
            // Nota: Después de transfer_waiting_processes_to_next_io, la lista debería estar vacía o solo contener
            // procesos que no pudieron ser transferidos (si no hay otro IO con el mismo nombre)
            if (io_device->processes_waiting_io != NULL)
            {
                while (!list_is_empty(io_device->processes_waiting_io))
                {
                    process_io_t *process_io = (process_io_t *)list_remove(io_device->processes_waiting_io, 0);
                    if (process_io != NULL && process_io->pcb != NULL)
                    {
                        transition_state(process_io->pcb, EXIT, logger);
                        add_to_exit_queue(process_io->pcb,logger);
                        free(process_io); // Liberar la estructura process_io_t
                    }
                    
                }
            }

            // PASO 4: Eliminar el dispositivo IO de la lista
            io_device->nombre=NULL;
            io_device->socket=-7;
            
            return; // Terminamos después de procesar el dispositivo encontrado
        }
    }
}

int check_if_process_waiting_list_is_null(int socket)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return 0; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (io_device->socket == socket)
        {
            if (io_device->processes_waiting_io == NULL || list_is_empty(io_device->processes_waiting_io))
            {
                return 1; // La lista de espera del dispositivo IO esta vacia
            }
            return 0; // La lista de espera del dispositivo IO no esta vacia
        }
    }
    return -1; // Dispositivo IO no encontrado
}

int check_process_in_charge_is_null(int socket)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return 0; // No hay dispositivos IO conectados
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (io_device->socket == socket)
        {
            if (io_device->process_in_charge == NULL)
            {
                return 1; // No hay proceso en ejecución en el dispositivo IO
            }
            return 0; // Hay un proceso en ejecución en el dispositivo IO
        }
    }
    return -1; // Dispositivo IO no encontrado
}

// Pasarle la lista de processes_wating al proximo io con mismo nombre
void transfer_waiting_processes_to_next_io(int source_socket)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return; // No hay dispositivos IO conectados
    }

    IOs_conectados_t *source_io = NULL;
    IOs_conectados_t *target_io = NULL;
    char *io_name = NULL;

    // Buscar el dispositivo IO fuente por socket
    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (io_device->socket == source_socket)
        {
            source_io = io_device;
            io_name = io_device->nombre;
            break;
        }
    }

    // Si no se encontró el IO fuente, retornar
    if (source_io == NULL || io_name == NULL)
    {
        return;
    }

    // Buscar el siguiente dispositivo IO con el mismo nombre (diferente socket)
    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (strcmp(io_device->nombre, io_name) == 0 && io_device->socket != source_socket)
        {
            target_io = io_device;
            break;
        }
    }

    // Si no se encontró un IO destino con el mismo nombre, retornar
    if (target_io == NULL)
    {
        return;
    }

    // Transferir todos los procesos en espera del IO fuente al IO destino
    if (source_io->processes_waiting_io != NULL && !list_is_empty(source_io->processes_waiting_io))
    {
        // Si el IO destino no tiene lista de procesos esperando, asegurar que esté inicializada
        if (target_io->processes_waiting_io == NULL)
        {
            target_io->processes_waiting_io = list_create();
        }

        // Transferir todos los procesos de la lista fuente a la lista destino
        while (!list_is_empty(source_io->processes_waiting_io))
        {
            process_io_t *process = (process_io_t *)list_remove(source_io->processes_waiting_io, 0);
            list_add(target_io->processes_waiting_io, process);
        }
    }
}