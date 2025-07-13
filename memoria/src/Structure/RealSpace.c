#include "../Include/Structure/RealSpace.h"
#include <string.h>
#include <pthread.h>

real_memory_space_t* create_real_memory_space(uint32_t total_size, uint32_t page_size) {
    real_memory_space_t* memory_space = malloc(sizeof(real_memory_space_t));
    if (memory_space == NULL) return NULL;
    
    // Alocar el espacio contiguo de memoria
    memory_space->memory_space = malloc(total_size);
    if (memory_space->memory_space == NULL) {
        free(memory_space);
        return NULL;
    }
    
    // Inicializar la memoria con ceros
    memset(memory_space->memory_space, 0, total_size);
    
    memory_space->total_size = total_size;
    memory_space->page_size = page_size;
    memory_space->frame_count = total_size / page_size;
    
    // Configurar parámetros de memoria dinámica
    memory_space->initial_size = total_size;
    memory_space->min_size = page_size * 10; // Mínimo 10 páginas
    memory_space->max_size = total_size * 10; // Máximo 10x el tamaño inicial
    memory_space->expansion_factor = 2; // Duplicar tamaño al expandir
    
    // Crear bitmap de marcos
    memory_space->frame_bitmap = calloc(memory_space->frame_count, sizeof(bool));
    if (memory_space->frame_bitmap == NULL) {
        free(memory_space->memory_space);
        free(memory_space);
        return NULL;
    }
    
    // Inicializar mutex
    if (pthread_mutex_init(&memory_space->memory_mutex, NULL) != 0) {
        free(memory_space->frame_bitmap);
        free(memory_space->memory_space);
        free(memory_space);
        return NULL;
    }
    
    return memory_space;
}

void destroy_real_memory_space(real_memory_space_t* memory_space) {
    if (memory_space == NULL) return;
    
    pthread_mutex_destroy(&memory_space->memory_mutex);
    
    if (memory_space->frame_bitmap != NULL) {
        free(memory_space->frame_bitmap);
    }
    
    if (memory_space->memory_space != NULL) {
        free(memory_space->memory_space);
    }
    
    free(memory_space);
}

bool read_memory_byte(real_memory_space_t* memory_space, uint32_t physical_address, uint8_t* value, t_log* logger) {
    if (memory_space == NULL || value == NULL) {
        log_error(logger, "Parámetros inválidos para lectura de memoria");
        return false;
    }
    
    if (!is_valid_physical_address(memory_space, physical_address)) {
        log_error(logger, "Dirección física inválida: %u", physical_address);
        return false;
    }
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    
    uint8_t* memory_ptr = (uint8_t*)memory_space->memory_space;
    *value = memory_ptr[physical_address];
    
    pthread_mutex_unlock(&memory_space->memory_mutex);
    
    return true;
}

bool write_memory_byte(real_memory_space_t* memory_space, uint32_t physical_address, uint8_t value, t_log* logger) {
    if (memory_space == NULL) {
        log_error(logger, "Espacio de memoria inválido para escritura");
        return false;
    }
    
    if (!is_valid_physical_address(memory_space, physical_address)) {
        log_error(logger, "Dirección física inválida: %u", physical_address);
        return false;
    }
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    
    uint8_t* memory_ptr = (uint8_t*)memory_space->memory_space;
    memory_ptr[physical_address] = value;
    
    pthread_mutex_unlock(&memory_space->memory_mutex);
    
    return true;
}

bool read_memory_page(real_memory_space_t* memory_space, uint32_t frame_number, void* buffer, t_log* logger) {
    if (memory_space == NULL || buffer == NULL) {
        log_error(logger, "Parámetros inválidos para lectura de página");
        return false;
    }
    
    if (frame_number >= memory_space->frame_count) {
        log_error(logger, "Número de marco inválido: %u >= %u", frame_number, memory_space->frame_count);
        return false;
    }
    
    uint32_t start_address = get_frame_start_address(frame_number, memory_space->page_size);
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    
    uint8_t* memory_ptr = (uint8_t*)memory_space->memory_space;
    memcpy(buffer, memory_ptr + start_address, memory_space->page_size);
    
    pthread_mutex_unlock(&memory_space->memory_mutex);
    
    return true;
}

bool write_memory_page(real_memory_space_t* memory_space, uint32_t frame_number, const void* data, t_log* logger) {
    if (memory_space == NULL || data == NULL) {
        log_error(logger, "Parámetros inválidos para escritura de página");
        return false;
    }
    
    if (frame_number >= memory_space->frame_count) {
        log_error(logger, "Número de marco inválido: %u >= %u", frame_number, memory_space->frame_count);
        return false;
    }
    
    uint32_t start_address = get_frame_start_address(frame_number, memory_space->page_size);
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    
    uint8_t* memory_ptr = (uint8_t*)memory_space->memory_space;
    memcpy(memory_ptr + start_address, data, memory_space->page_size);
    
    pthread_mutex_unlock(&memory_space->memory_mutex);
    
    return true;
}

uint32_t get_frame_start_address(uint32_t frame_number, uint32_t page_size) {
    return frame_number * page_size;
}

uint32_t get_frame_from_address(uint32_t physical_address, uint32_t page_size) {
    return physical_address / page_size;
}

bool is_valid_physical_address(real_memory_space_t* memory_space, uint32_t physical_address) {
    if (memory_space == NULL) return false;
    return physical_address < memory_space->total_size;
}

bool expand_memory_space(real_memory_space_t* memory_space, uint32_t additional_size, t_log* logger) {
    if (memory_space == NULL || logger == NULL) {
        return false;
    }
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    
    uint32_t new_size = memory_space->total_size + additional_size;
    
    // Verificar límites
    if (new_size > memory_space->max_size) {
        log_error(logger, "No se puede expandir memoria: nuevo tamaño %u excede máximo %u", 
                 new_size, memory_space->max_size);
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return false;
    }
    
    // Redimensionar el espacio de memoria
    void* new_memory = realloc(memory_space->memory_space, new_size);
    if (new_memory == NULL) {
        log_error(logger, "Error al reasignar memoria para expansión");
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return false;
    }
    
    memory_space->memory_space = new_memory;
    
    // Inicializar la nueva memoria con ceros
    memset((char*)memory_space->memory_space + memory_space->total_size, 0, additional_size);
    
    // Actualizar tamaño y frame count
    uint32_t old_frame_count = memory_space->frame_count;
    memory_space->total_size = new_size;
    memory_space->frame_count = new_size / memory_space->page_size;
    
    // Redimensionar bitmap
    bool* new_bitmap = realloc(memory_space->frame_bitmap, memory_space->frame_count * sizeof(bool));
    if (new_bitmap == NULL) {
        log_error(logger, "Error al redimensionar bitmap de marcos");
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return false;
    }
    
    memory_space->frame_bitmap = new_bitmap;
    
    // Inicializar nuevos marcos como libres
    for (uint32_t i = old_frame_count; i < memory_space->frame_count; i++) {
        memory_space->frame_bitmap[i] = false;
    }
    
    log_info(logger, "Memoria expandida: %u -> %u bytes (%u marcos adicionales)", 
             memory_space->total_size - additional_size, new_size, memory_space->frame_count - old_frame_count);
    
    pthread_mutex_unlock(&memory_space->memory_mutex);
    return true;
}

bool contract_memory_space(real_memory_space_t* memory_space, uint32_t reduction_size, t_log* logger) {
    if (memory_space == NULL || logger == NULL) {
        return false;
    }
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    
    uint32_t new_size = memory_space->total_size - reduction_size;
    
    // Verificar límites
    if (new_size < memory_space->min_size) {
        log_error(logger, "No se puede contraer memoria: nuevo tamaño %u es menor al mínimo %u", 
                 new_size, memory_space->min_size);
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return false;
    }
    
    // Verificar que no haya datos en la región a eliminar
    uint32_t frames_to_remove = reduction_size / memory_space->page_size;
    uint32_t start_frame = memory_space->frame_count - frames_to_remove;
    
    for (uint32_t i = start_frame; i < memory_space->frame_count; i++) {
        if (memory_space->frame_bitmap[i]) {
            log_error(logger, "No se puede contraer memoria: marco %u está ocupado", i);
            pthread_mutex_unlock(&memory_space->memory_mutex);
            return false;
        }
    }
    
    // Redimensionar el espacio de memoria
    void* new_memory = realloc(memory_space->memory_space, new_size);
    if (new_memory == NULL) {
        log_error(logger, "Error al reasignar memoria para contracción");
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return false;
    }
    
    memory_space->memory_space = new_memory;
    
    // Actualizar tamaño y frame count
    uint32_t old_frame_count = memory_space->frame_count;
    memory_space->total_size = new_size;
    memory_space->frame_count = new_size / memory_space->page_size;
    
    // Redimensionar bitmap
    bool* new_bitmap = realloc(memory_space->frame_bitmap, memory_space->frame_count * sizeof(bool));
    if (new_bitmap == NULL) {
        log_error(logger, "Error al redimensionar bitmap de marcos");
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return false;
    }
    
    memory_space->frame_bitmap = new_bitmap;
    
    log_info(logger, "Memoria contraída: %u -> %u bytes (%u marcos removidos)", 
             memory_space->total_size + reduction_size, new_size, old_frame_count - memory_space->frame_count);
    
    pthread_mutex_unlock(&memory_space->memory_mutex);
    return true;
}

bool can_expand_memory(real_memory_space_t* memory_space, uint32_t required_size) {
    if (memory_space == NULL) return false;
    
    uint32_t new_size = memory_space->total_size + required_size;
    return new_size <= memory_space->max_size;
}

uint32_t calculate_optimal_expansion(real_memory_space_t* memory_space, uint32_t required_size) {
    if (memory_space == NULL) return 0;
    
    // Calcular expansión óptima basada en el factor de expansión
    uint32_t optimal_size = memory_space->total_size * memory_space->expansion_factor;
    uint32_t min_required = memory_space->total_size + required_size;
    
    // Retornar el máximo entre el tamaño óptimo y el mínimo requerido
    return (optimal_size > min_required) ? optimal_size - memory_space->total_size : required_size;
}

bool resize_memory_space(real_memory_space_t* memory_space, uint32_t new_size, t_log* logger) {
    if (memory_space == NULL || logger == NULL) {
        return false;
    }
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    
    // Verificar límites
    if (new_size < memory_space->min_size || new_size > memory_space->max_size) {
        log_error(logger, "Nuevo tamaño %u fuera de límites [%u, %u]", 
                 new_size, memory_space->min_size, memory_space->max_size);
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return false;
    }
    
    if (new_size == memory_space->total_size) {
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return true; // No hay cambios necesarios
    }
    
    // Redimensionar memoria
    void* new_memory = realloc(memory_space->memory_space, new_size);
    if (new_memory == NULL) {
        log_error(logger, "Error al redimensionar memoria a %u bytes", new_size);
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return false;
    }
    
    memory_space->memory_space = new_memory;
    
    // Si se está expandiendo, inicializar nueva memoria con ceros
    if (new_size > memory_space->total_size) {
        memset((char*)memory_space->memory_space + memory_space->total_size, 0, 
               new_size - memory_space->total_size);
    }
    
    // Actualizar frame count
    uint32_t old_frame_count = memory_space->frame_count;
    memory_space->total_size = new_size;
    memory_space->frame_count = new_size / memory_space->page_size;
    
    // Redimensionar bitmap
    bool* new_bitmap = realloc(memory_space->frame_bitmap, memory_space->frame_count * sizeof(bool));
    if (new_bitmap == NULL) {
        log_error(logger, "Error al redimensionar bitmap de marcos");
        pthread_mutex_unlock(&memory_space->memory_mutex);
        return false;
    }
    
    memory_space->frame_bitmap = new_bitmap;
    
    // Si se está expandiendo, inicializar nuevos marcos como libres
    if (memory_space->frame_count > old_frame_count) {
        for (uint32_t i = old_frame_count; i < memory_space->frame_count; i++) {
            memory_space->frame_bitmap[i] = false;
        }
    }
    
    log_info(logger, "Memoria redimensionada: %u -> %u bytes (%u marcos)", 
             memory_space->total_size, new_size, memory_space->frame_count);
    
    pthread_mutex_unlock(&memory_space->memory_mutex);
    return true;
}

// Funciones de gestión de marcos centralizadas
bool is_frame_allocated(real_memory_space_t* memory_space, uint32_t frame_number) {
    if (memory_space == NULL) return false;
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    bool allocated = (frame_number < memory_space->frame_count) ? memory_space->frame_bitmap[frame_number] : false;
    pthread_mutex_unlock(&memory_space->memory_mutex);
    return allocated;
}

void allocate_frame(real_memory_space_t* memory_space, uint32_t frame_number) {
    if (memory_space == NULL) return;
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    if (frame_number < memory_space->frame_count) {
        memory_space->frame_bitmap[frame_number] = true;
    }
    pthread_mutex_unlock(&memory_space->memory_mutex);
}

void free_frame(real_memory_space_t* memory_space, uint32_t frame_number) {
    if (memory_space == NULL) return;
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    if (frame_number < memory_space->frame_count) {
        memory_space->frame_bitmap[frame_number] = false;
    }
    pthread_mutex_unlock(&memory_space->memory_mutex);
}

uint32_t find_free_frame(real_memory_space_t* memory_space) {
    if (memory_space == NULL) return UINT32_MAX;
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    uint32_t free_frame = UINT32_MAX;
    
    for (uint32_t i = 0; i < memory_space->frame_count; i++) {
        if (!memory_space->frame_bitmap[i]) {
            free_frame = i;
            memory_space->frame_bitmap[i] = true;
            break;
        }
    }
    
    pthread_mutex_unlock(&memory_space->memory_mutex);
    return free_frame;
}

uint32_t get_available_frames_count(real_memory_space_t* memory_space) {
    if (memory_space == NULL) return 0;
    
    pthread_mutex_lock(&memory_space->memory_mutex);
    uint32_t available_count = 0;
    
    for (uint32_t i = 0; i < memory_space->frame_count; i++) {
        if (!memory_space->frame_bitmap[i]) {
            available_count++;
        }
    }
    
    pthread_mutex_unlock(&memory_space->memory_mutex);
    return available_count;
}
