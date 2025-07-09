#include "../Include/Communication/cpu_connections_list.h"
#include <stdlib.h>                   // Para malloc
#include <commons/collections/list.h> // Para t_list y funciones de lista

static t_list *cpus_connected_list = NULL; // Lista global de CPUs conectadas

// Se asume que los IDs de CPU no son negativos. -1 se utiliza como centinela para IDs/sockets no establecidos.

// Funcion para inicializar la lista de CPUs conectadas. Debe llamarse antes de usar otras funciones.
void init_cpus_connected_list()
{
    if (cpus_connected_list == NULL)
    {
        cpus_connected_list = list_create();
    }
}

void liberar_process_in_charge_por_socket_dispatch(int socket_dispatch) {
    if (cpus_connected_list == NULL) return;
    for (int i = 0; i < list_size(cpus_connected_list); i++) {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->socket_dispatch == socket_dispatch) {
            cpu_entry->process_in_charge = NULL;
            return;
        }
    }
}

void manage_cpu_dispatch_connection(int cpu_id, int socket_dispatch)
{
    if (cpus_connected_list == NULL)
    { // Ensure list is initialized
        // Consider logging an error or auto-initializing
        return;
    }
    // 1. Verificar si ya existe una conexión de despacho para este ID de CPU
    for (int i = 0; i < list_size(cpus_connected_list); i++)
    {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->dispatch_id == cpu_id)
        {
            cpu_entry->socket_dispatch = socket_dispatch; // Actualizar socket
            return;                                       // Encontrado y actualizado
        }
    }

    // 2. Si no, verificar si existe una conexión de interrupción para este ID de CPU (para emparejarlos)
    for (int i = 0; i < list_size(cpus_connected_list); i++)
    {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->interrupt_id == cpu_id)
        {
            // Se encontró una entrada existente mediante interrupt_id, ahora agregar información de despacho
            cpu_entry->dispatch_id = cpu_id;
            cpu_entry->socket_dispatch = socket_dispatch;
            return; // Emparejado
        }
    }

    // 3. Si no existe ninguna entrada para este ID de CPU, crear una nueva
    CPUs_conectadas_t *new_cpu_entry = malloc(sizeof(CPUs_conectadas_t));
    if (new_cpu_entry == NULL)
    {
        // Manejar fallo de malloc, ej: registrar un error
        perror("Fallo al asignar memoria para la nueva entrada de CPU");
        return;
    }
    new_cpu_entry->dispatch_id = cpu_id;
    new_cpu_entry->socket_dispatch = socket_dispatch;
    new_cpu_entry->interrupt_id = -1;     // Marcar parte de interrupción como aún no conectada
    new_cpu_entry->socket_interrupt = -1; // Marcar socket de interrupción como no establecido
    new_cpu_entry->process_in_charge = NULL;

    list_add(cpus_connected_list, new_cpu_entry);
    post_free_cpus();
}

void manage_cpu_interrupt_connection(int cpu_id, int socket_interrupt)
{
    if (cpus_connected_list == NULL)
    { // Ensure list is initialized
        // Consider logging an error or auto-initializing
        return;
    }
    // 1. Verificar si ya existe una conexión de interrupción para este ID de CPU
    for (int i = 0; i < list_size(cpus_connected_list); i++)
    {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->interrupt_id == cpu_id)
        {
            cpu_entry->socket_interrupt = socket_interrupt; // Actualizar socket
            return;                                         // Encontrado y actualizado
        }
    }

    // 2. Si no, verificar si existe una conexión de despacho para este ID de CPU (para emparejarlos)
    for (int i = 0; i < list_size(cpus_connected_list); i++)
    {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->dispatch_id == cpu_id)
        {
            // Se encontró una entrada existente mediante dispatch_id, ahora agregar información de interrupción
            cpu_entry->interrupt_id = cpu_id;
            cpu_entry->socket_interrupt = socket_interrupt;
            return; // Emparejado
        }
    }

    // 3. Si no existe ninguna entrada para este ID de CPU, crear una nueva
    CPUs_conectadas_t *new_cpu_entry = malloc(sizeof(CPUs_conectadas_t));
    if (new_cpu_entry == NULL)
    {
        // Manejar fallo de malloc, ej: registrar un error
        perror("Fallo al asignar memoria para la nueva entrada de CPU");
        return;
    }
    new_cpu_entry->interrupt_id = cpu_id;
    new_cpu_entry->socket_interrupt = socket_interrupt;
    new_cpu_entry->dispatch_id = -1;     // Marcar parte de despacho como aún no conectada
    new_cpu_entry->socket_dispatch = -1; // Marcar socket de despacho como no establecido
    new_cpu_entry->process_in_charge = NULL;

    list_add(cpus_connected_list, new_cpu_entry);
}

CPUs_conectadas_t *find_free_cpu(t_log *logger)
{
    if (cpus_connected_list == NULL || list_is_empty(cpus_connected_list))
    { // Ensure list is initialized and not empty
        log_error(logger, "find_free_cpu: La lista de CPUs conectadas no está inicializada o está vacía.");
        return NULL;
    }
    for (int i = 0; i < list_size(cpus_connected_list); i++)
    {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->process_in_charge == NULL)
        {
            log_debug(logger, "find_free_cpu: CPU libre encontrada con ID: %d", cpu_entry->dispatch_id);
            return cpu_entry; // CPU libre encontrada
        }
    }
    log_error(logger, "find_free_cpu: No se encontró una CPU libre.");
    return NULL; // No se encontró CPU libre
}