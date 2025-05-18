#include "../Include/Communication/connections_list.h"
#include <stdlib.h>                   // For malloc
#include <commons/collections/list.h> // For t_list and list functions

// Note: Assumes t_list is used for managing CPU connections.
// Assumes CPU IDs are non-negative. -1 is used as a sentinel for unset IDs/sockets.

void manage_cpu_dispatch_connection(t_list *cpus_connected_list, int cpu_id, int socket_dispatch)
{
    // 1. Check if this dispatch connection for this CPU ID already exists
    for (int i = 0; i < list_size(cpus_connected_list); i++)
    {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->dispatch_id == cpu_id)
        {
            cpu_entry->socket_dispatch = socket_dispatch; // Update socket
            return;                                       // Found and updated
        }
    }

    // 2. If not, check if an interrupt connection for this CPU ID exists (to pair them)
    for (int i = 0; i < list_size(cpus_connected_list); i++)
    {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->interrupt_id == cpu_id)
        {
            // Found an existing entry via interrupt_id, now add dispatch info
            cpu_entry->dispatch_id = cpu_id;
            cpu_entry->socket_dispatch = socket_dispatch;
            return; // Paired
        }
    }

    // 3. If no existing entry for this CPU ID at all, create a new one
    CPUs_conectadas_t *new_cpu_entry = malloc(sizeof(CPUs_conectadas_t));
    if (new_cpu_entry == NULL)
    {
        // Handle malloc failure, e.g., log an error
        perror("Failed to allocate memory for new CPU entry");
        return;
    }
    new_cpu_entry->dispatch_id = cpu_id;
    new_cpu_entry->socket_dispatch = socket_dispatch;
    new_cpu_entry->interrupt_id = -1;     // Mark interrupt part as not yet connected
    new_cpu_entry->socket_interrupt = -1; // Mark interrupt socket as not set
    new_cpu_entry->proceso_usandola = NULL;

    list_add(cpus_connected_list, new_cpu_entry);
}

void manage_cpu_interrupt_connection(t_list *cpus_connected_list, int cpu_id, int socket_interrupt)
{
    // 1. Check if this interrupt connection for this CPU ID already exists
    for (int i = 0; i < list_size(cpus_connected_list); i++)
    {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->interrupt_id == cpu_id)
        {
            cpu_entry->socket_interrupt = socket_interrupt; // Update socket
            return;                                         // Found and updated
        }
    }

    // 2. If not, check if a dispatch connection for this CPU ID exists (to pair them)
    for (int i = 0; i < list_size(cpus_connected_list); i++)
    {
        CPUs_conectadas_t *cpu_entry = list_get(cpus_connected_list, i);
        if (cpu_entry->dispatch_id == cpu_id)
        {
            // Found an existing entry via dispatch_id, now add interrupt info
            cpu_entry->interrupt_id = cpu_id;
            cpu_entry->socket_interrupt = socket_interrupt;
            return; // Paired
        }
    }

    // 3. If no existing entry for this CPU ID at all, create a new one
    CPUs_conectadas_t *new_cpu_entry = malloc(sizeof(CPUs_conectadas_t));
    if (new_cpu_entry == NULL)
    {
        // Handle malloc failure, e.g., log an error
        perror("Failed to allocate memory for new CPU entry");
        return;
    }
    new_cpu_entry->interrupt_id = cpu_id;
    new_cpu_entry->socket_interrupt = socket_interrupt;
    new_cpu_entry->dispatch_id = -1;     // Mark dispatch part as not yet connected
    new_cpu_entry->socket_dispatch = -1; // Mark dispatch socket as not set
    new_cpu_entry->proceso_usandola = NULL;

    list_add(cpus_connected_list, new_cpu_entry);
}
