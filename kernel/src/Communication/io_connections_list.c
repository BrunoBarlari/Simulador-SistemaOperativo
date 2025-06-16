#include "../Include/Communication/io_connections_list.h" // Corrected include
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
                t_pcb *pcb = list_remove(io_device->processes_waiting_io, 0);
                free(pcb); // Liberar el PCB si ya no se necesita
            }
            return; // Se removio el primer proceso de la lista de espera del dispositivo IO
        }
    }
}

t_pcb *get_first_process_from_io(char *io_nombre)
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
                return (t_pcb *)list_get(io_device->processes_waiting_io, 0); // Retorna el primer PCB de la lista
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
        if (strcmp(io_device->nombre, nombre) == 0)
        {
            return true;
        }
    }
    return false;
}

// Agrega un PCB a la lista de espera del primer dispositivo IO encontrado con el nombre dado.
// Retorna true si el PCB fue agregado, false si el dispositivo IO no se encontro.
bool add_pcb_to_io_wait_queue(char *io_nombre, t_pcb *pcb)
{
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
                list_add(io_device->processes_waiting_io, pcb);
                return true;
            }
            return false; // La lista de espera del dispositivo no esta inicializada (no deberia pasar si se usa add_io_device)
        }
    }
    return false; // Dispositivo IO no encontrado
}

// Verifica si algun dispositivo IO con el nombre dado tiene procesos esperando en su lista.
bool io_has_waiting_processes(char *io_nombre)
{
    if (ios_connected_list == NULL || list_is_empty(ios_connected_list))
    {
        return false;
    }

    for (int i = 0; i < list_size(ios_connected_list); i++)
    {
        IOs_conectados_t *io_device = (IOs_conectados_t *)list_get(ios_connected_list, i);
        if (strcmp(io_device->nombre, io_nombre) == 0)
        {
            if (io_device->processes_waiting_io != NULL && !list_is_empty(io_device->processes_waiting_io))
            {
                return true;
            }
        }
    }
    return false; // Ningun dispositivo IO con ese nombre tiene procesos esperando, o no se encontro el dispositivo.
}

// TODO:  Nota: Faltarian funciones para remover dispositivos IO y para liberar la memoria
//  de la lista global y todos sus elementos (incluyendo los nombres duplicados y las listas internas).