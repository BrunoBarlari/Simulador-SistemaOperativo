#include "../Include/Structure/SwapMemory.h"
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>

swap_memory_t* create_swap_memory(const char* file_path, uint32_t total_swap_size, uint32_t page_size, uint32_t max_entries, t_log* logger) {
 
    swap_memory_t* swap_memory = malloc(sizeof(swap_memory_t));
    if (swap_memory == NULL) return NULL;
    
    // Duplicar la ruta del archivo
    swap_memory->swap_file_path = strdup(file_path);
    if (swap_memory->swap_file_path == NULL) {
        free(swap_memory);
        return NULL;
    }
    
    // Crear o abrir el archivo SWAP
      swap_memory->swap_file = fopen(file_path, "wb+");
    if (swap_memory->swap_file == NULL) {
        log_error(logger, "Error al crear o abrir el archivo de SWAP en: %s", file_path);
        free(swap_memory->swap_file_path);
        free(swap_memory);
        return NULL;
    }
    // 2. Extender el archivo al tamaño total deseado.
    if (ftruncate(fileno(swap_memory->swap_file), total_swap_size) != 0) {
        log_error(logger, "Error al establecer el tamaño del archivo de SWAP a %u bytes.", total_swap_size);
        fclose(swap_memory->swap_file);
        free(swap_memory->swap_file_path);
        free(swap_memory);
        return NULL;
    }
    
    
   swap_memory->total_size = total_swap_size;
    swap_memory->used_size = 0;
    swap_memory->block_size = page_size; 
    swap_memory->total_blocks = total_swap_size / page_size;
    swap_memory->max_entries = max_entries;
    swap_memory->entry_count = 0;
    
    // Crear bitmap de bloques
    swap_memory->block_bitmap = calloc(swap_memory->total_blocks, sizeof(bool));
    if (swap_memory->block_bitmap == NULL) {
        fclose(swap_memory->swap_file);
        free(swap_memory->swap_file_path);
        free(swap_memory);
        return NULL;
    }
    
    // Crear array de entradas
    swap_memory->entries = calloc(max_entries, sizeof(swap_entry_t));
    if (swap_memory->entries == NULL) {
        free(swap_memory->block_bitmap);
        fclose(swap_memory->swap_file);
        free(swap_memory->swap_file_path);
        free(swap_memory);
        return NULL;
    }
    
    // Inicializar entradas
    for (uint32_t i = 0; i < max_entries; i++) {
        swap_memory->entries[i].is_valid = false;
    }
    
    // Inicializar mutex
    if (pthread_mutex_init(&swap_memory->swap_mutex, NULL) != 0) {
        free(swap_memory->entries);
        free(swap_memory->block_bitmap);
        fclose(swap_memory->swap_file);
        free(swap_memory->swap_file_path);
        free(swap_memory);
        return NULL;
    }
    
    return swap_memory;
}

void destroy_swap_memory(swap_memory_t* swap_memory) {
    if (swap_memory == NULL) return;
    
    pthread_mutex_destroy(&swap_memory->swap_mutex);
    
    if (swap_memory->entries != NULL) {
        free(swap_memory->entries);
    }
    
    if (swap_memory->block_bitmap != NULL) {
        free(swap_memory->block_bitmap);
    }
    
    if (swap_memory->swap_file != NULL) {
        fclose(swap_memory->swap_file);
    }
    
    if (swap_memory->swap_file_path != NULL) {
        free(swap_memory->swap_file_path);
    }
    
    free(swap_memory);
}


bool write_page_to_swap(swap_memory_t* swap_memory, uint32_t pid, uint32_t page_number, const void* page_data, uint32_t page_size, int swap_delay, t_log* logger) {
    if (swap_memory == NULL || page_data == NULL) {
        log_error(logger, "Parámetros inválidos para escritura en SWAP");
        return false;
    }

    swap_entry_t* existing_entry = find_swap_entry(swap_memory, pid, page_number);

    if (existing_entry != NULL) {
        log_debug(logger, "Actualizando página existente en SWAP: PID=%u, Page=%u, Offset=%u", pid, page_number, existing_entry->offset);

        pthread_mutex_lock(&swap_memory->swap_mutex);
        fseek(swap_memory->swap_file, existing_entry->offset, SEEK_SET);
        if (fwrite(page_data, 1, page_size, swap_memory->swap_file) != page_size) {
            log_error(logger, "Error al escribir página en SWAP");
            pthread_mutex_unlock(&swap_memory->swap_mutex);
            return false;
        }
        fflush(swap_memory->swap_file); // Asegurarse de que los datos se escriban inmediatamente
        pthread_mutex_unlock(&swap_memory->swap_mutex);

        existing_entry->size = page_size;
        existing_entry->is_valid = true;
    } else {
        if (swap_memory->entry_count >= swap_memory->max_entries) {
            log_error(logger, "No hay espacio para más entradas en SWAP");
            return false;
        }

        uint32_t offset = allocate_swap_space(swap_memory, page_size);
        if (offset == UINT32_MAX) {
            log_error(logger, "No hay espacio suficiente en archivo SWAP");
            return false;
        }

        pthread_mutex_lock(&swap_memory->swap_mutex);
        fseek(swap_memory->swap_file, offset, SEEK_SET);
        if (fwrite(page_data, 1, page_size, swap_memory->swap_file) != page_size) {
            log_error(logger, "Error al escribir página en SWAP");
            pthread_mutex_unlock(&swap_memory->swap_mutex);
            return false;
        }
        fflush(swap_memory->swap_file); // Asegurarse de que los datos se escriban inmediatamente
        pthread_mutex_unlock(&swap_memory->swap_mutex);

        swap_entry_t* new_entry = &swap_memory->entries[swap_memory->entry_count++];
        new_entry->pid = pid;
        new_entry->page_number = page_number;
        new_entry->offset = offset;
        new_entry->size = page_size;
        new_entry->is_valid = true;

        log_debug(logger, "Página escrita en SWAP: PID=%u, Page=%u, Offset=%u, Size=%u", pid, page_number, offset, page_size);
    }

    return true;
}

// bool write_page_to_swap(swap_memory_t* swap_memory, uint32_t pid, uint32_t page_number, const void* page_data, uint32_t page_size, int swap_delay, t_log* logger) {
//     //usleep(swap_delay*1000);
//     if (swap_memory == NULL || page_data == NULL) {
//         log_error(logger, "Parámetros inválidos para escritura en SWAP");
//         return false;
//     }
    
//     // Buscar si ya existe una entrada para esta página
//     swap_entry_t* existing_entry = find_swap_entry(swap_memory, pid, page_number);
    
//     if (existing_entry != NULL) {
//         // Actualizar entrada existente
//         log_info(logger, "Actualizando página existente en SWAP: PID=%u, Page=%u, Offset=%u  y le agrego %s", pid, page_number, existing_entry->offset,page_data);
        
//         pthread_mutex_lock(&swap_mutex);
//         fseek(swap_memory->swap_file, existing_entry->offset, SEEK_SET);
//         if (fwrite(page_data, 1, page_size, swap_memory->swap_file) != page_size) {
//             log_error(logger, "Error al escribir página en SWAP");
//             return false;
//         }
//         pthread_mutex_unlock(&swap_mutex);

//         existing_entry->size = page_size;
//         existing_entry->is_valid = true;
//     } else {
//         // Crear nueva entrada
//         if (swap_memory->entry_count >= swap_memory->max_entries) {
//             log_error(logger, "No hay espacio para más entradas en SWAP");
//             return false;
//         }
        
//         uint32_t offset = allocate_swap_space(swap_memory, page_size);
//         if (offset == UINT32_MAX) {
//             log_error(logger, "No hay espacio suficiente en archivo SWAP");
//             return false;
//         }

//         pthread_mutex_lock(&swap_mutex);
//         // Escribir datos en el archivo
//         fseek(swap_memory->swap_file, offset, SEEK_SET);
//         if (fwrite(page_data, 1, page_size, swap_memory->swap_file) != page_size) {
//             log_error(logger, "Error al escribir página en SWAP");
//             return false;
//         }
//         pthread_mutex_unlock(&swap_mutex);
//         // Crear nueva entrada
//         swap_entry_t* new_entry = &swap_memory->entries[swap_memory->entry_count];
//         new_entry->pid = pid;
//         new_entry->page_number = page_number;
//         new_entry->offset = offset;
//         new_entry->size = page_size;
//         new_entry->is_valid = true;
        
//         swap_memory->entry_count++;
        
//         log_info(logger, "Página escrita en SWAP: PID=%u, Page=%u, Offset=%u, Size=%u", pid, page_number, offset, page_size);
//     }
    
//     return true;
// }



bool read_page_from_swap(swap_memory_t* swap_memory, uint32_t pid, uint32_t page_number, void* page_data, uint32_t page_size, int swap_delay, t_log* logger) {
    //usleep(swap_delay*1000);
    if (swap_memory == NULL || page_data == NULL) {
        log_error(logger, "Parámetros inválidos para lectura de SWAP");
        return false;
    }
    
    swap_entry_t* entry = find_swap_entry(swap_memory, pid, page_number);
    if (entry == NULL || !entry->is_valid) {
        log_error(logger, "Página no encontrada en SWAP: PID=%u, Page=%u", pid, page_number);
        return false;
    }
    
    // Leer datos del archivo
    //lock
    pthread_mutex_lock(&swap_memory->swap_mutex);
    fseek(swap_memory->swap_file, entry->offset, SEEK_SET);
    size_t bytes_read = fread(page_data, 1, page_size, swap_memory->swap_file);
    pthread_mutex_unlock(&swap_memory->swap_mutex);
    //unlock
    
    log_debug(logger, "Página leída de SWAP: PID=%u, Page=%u, Offset=%u, Size=%u  CONTENIDO=%s  Y LEYÓ %i", pid, page_number, entry->offset, page_size,page_data,bytes_read);
    
    return true;
}


swap_entry_t* find_swap_entry(swap_memory_t* swap_memory, uint32_t pid, uint32_t page_number) {
    if (swap_memory == NULL) return NULL;
    
    for (uint32_t i = 0; i < swap_memory->entry_count; i++) {
        swap_entry_t* entry = &swap_memory->entries[i];
        if (entry->is_valid && entry->pid == pid && entry->page_number == page_number) {
            return entry;
        }
    }
    
    return NULL;
}

uint32_t allocate_swap_space(swap_memory_t* swap_memory, uint32_t size) {
    if (swap_memory == NULL) return UINT32_MAX;
    
    // Calcular cuántos bloques necesitamos
    uint32_t blocks_needed = (size + swap_memory->block_size - 1) / swap_memory->block_size;
    
    // Buscar bloques consecutivos libres
    for (uint32_t i = 0; i <= swap_memory->total_blocks - blocks_needed; i++) {
        bool found = true;
        for (uint32_t j = 0; j < blocks_needed; j++) {
            if (swap_memory->block_bitmap[i + j]) {
                found = false;
                break;
            }
        }
        
        if (found) {
            // Asignar bloques
            allocate_blocks(swap_memory, i, blocks_needed);
            uint32_t offset = i * swap_memory->block_size;
            swap_memory->used_size += size;
            return offset;
        }
    }
    
    return UINT32_MAX; // No hay espacio suficiente
}

void free_swap_space(swap_memory_t* swap_memory, uint32_t offset, uint32_t size) {
    if (swap_memory == NULL) return;
    
    // Calcular bloques a liberar
    uint32_t start_block = offset / swap_memory->block_size;
    uint32_t blocks_to_free = (size + swap_memory->block_size - 1) / swap_memory->block_size;
    
    // Liberar bloques
    free_blocks(swap_memory, start_block, blocks_to_free);
    swap_memory->used_size -= size;
}

void remove_process_from_swap(swap_memory_t* swap_memory, uint32_t pid, t_log* logger) {
    if (swap_memory == NULL) {
        log_warning(logger, "SWAP inválido para remover proceso %u", pid);
        return;
    }
    
    uint32_t removed_count = 0;
    uint32_t total_size_freed = 0;
    
    for (uint32_t i = 0; i < swap_memory->entry_count; i++) {
        swap_entry_t* entry = &swap_memory->entries[i];
        if (entry->is_valid && entry->pid == pid) {
            log_debug(logger, "Removiendo página de SWAP: PID=%u, Page=%u, Offset=%u, Size=%u", 
                     pid, entry->page_number, entry->offset, entry->size);
            free_swap_space(swap_memory, entry->offset, entry->size);
            total_size_freed += entry->size;
            entry->is_valid = false;
            removed_count++;
        }
    }
    
    if (removed_count > 0) {
        log_debug(logger, "Proceso removido de SWAP: PID=%u, Páginas removidas=%u, Tamaño total liberado=%u bytes", 
                pid, removed_count, total_size_freed);
    } else {
        log_debug(logger, "Proceso %u no tenía páginas en SWAP", pid);
    }
}

// Funciones auxiliares para gestión de bloques
uint32_t get_available_blocks_count(swap_memory_t* swap_memory) {
    if (swap_memory == NULL) return 0;
    
    uint32_t available_count = 0;
    for (uint32_t i = 0; i < swap_memory->total_blocks; i++) {
        if (!swap_memory->block_bitmap[i]) {
            available_count++;
        }
    }
    return available_count;
}

bool is_block_allocated(swap_memory_t* swap_memory, uint32_t block_number) {
    if (swap_memory == NULL || block_number >= swap_memory->total_blocks) return false;
    return swap_memory->block_bitmap[block_number];
}

void allocate_blocks(swap_memory_t* swap_memory, uint32_t start_block, uint32_t block_count) {
    if (swap_memory == NULL) return;
    
    for (uint32_t i = 0; i < block_count && start_block + i < swap_memory->total_blocks; i++) {
        swap_memory->block_bitmap[start_block + i] = true;
    }
}

void free_blocks(swap_memory_t* swap_memory, uint32_t start_block, uint32_t block_count) {
    if (swap_memory == NULL) return;
    
    for (uint32_t i = 0; i < block_count && start_block + i < swap_memory->total_blocks; i++) {
        swap_memory->block_bitmap[start_block + i] = false;
    }
}

bool remove_page_from_swap(swap_memory_t* swap_memory, uint32_t pid, uint32_t page_number, t_log* logger) {
    if (swap_memory == NULL) {
        return false;
    }

    // Busca la entrada de la página en la tabla de SWAP
    swap_entry_t* entry = find_swap_entry(swap_memory, pid, page_number);

    if (entry != NULL && entry->is_valid) {
        log_debug(logger, "Removiendo página de SWAP: PID=%u, Page=%u, Offset=%u, Size=%u",
                 pid, page_number, entry->offset, entry->size);

        // Libera los bloques en el bitmap
        free_swap_space(swap_memory, entry->offset, entry->size);

        // Marca la entrada como inválida para que el slot pueda ser reutilizado
        entry->is_valid = false;

        // Nota: No decrementamos entry_count aquí para permitir la reutilización de slots.
        // La gestión de entry_count se hará en la función de escritura.

        return true;
    }

    return false; // La página no estaba en SWAP o ya era inválida
}
