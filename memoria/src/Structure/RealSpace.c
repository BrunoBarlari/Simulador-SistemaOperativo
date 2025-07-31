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
    if (total_size % page_size != 0) {
        memory_space->frame_count++; // Asegurar que haya un marco para el resto
    }
    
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



bool write_memory_byte(real_memory_space_t* memory_space, uint32_t physical_address, uint8_t value, t_log* logger) {
    if (memory_space == NULL) {
        log_error(logger, "Espacio de memoria inválido para escritura");
        return false;
    }
    
    if (!is_valid_physical_address(memory_space, physical_address)) {
        log_error(logger, "Dirección física inválida: %u", physical_address);
        return false;
    }
    
    uint8_t* memory_ptr = (uint8_t*)memory_space->memory_space;
    memory_ptr[physical_address] = value;
    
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
    
    uint8_t* memory_ptr = (uint8_t*)memory_space->memory_space;
    memcpy(buffer, memory_ptr + start_address, memory_space->page_size);
    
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
    
    uint8_t* memory_ptr = (uint8_t*)memory_space->memory_space;
    memcpy(memory_ptr + start_address, data, memory_space->page_size);
    
    return true;
}


bool write_memory_buffer(real_memory_space_t* memory_space, uint32_t physical_address, const void* data, uint32_t size, t_log* logger) {
    if (memory_space == NULL || data == NULL) {
        log_error(logger, "Parámetros inválidos para escritura de buffer");
        return false;
    }
    
    if (!is_valid_physical_address(memory_space, physical_address)) {
        log_error(logger, "Dirección física inválida: %u", physical_address);
        return false;
    }
    
    // Verificar que la escritura no exceda los límites de memoria
    if (physical_address + size > memory_space->total_size) {
        log_error(logger, "Escritura excede límites de memoria: addr=%u, size=%u, total=%u", 
                 physical_address, size, memory_space->total_size);
        return false;
    }
    
    uint8_t* memory_ptr = (uint8_t*)memory_space->memory_space;
    memcpy(memory_ptr + physical_address, data, size);
    
    log_debug(logger, "Buffer escrito exitosamente: addr=%u, size=%u", physical_address, size);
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




// Funciones de gestión de marcos centralizadas
bool is_frame_allocated(real_memory_space_t* memory_space, uint32_t frame_number) {
    if (memory_space == NULL) return false;
    return (frame_number < memory_space->frame_count) ? memory_space->frame_bitmap[frame_number] : false;
}

void allocate_frame(real_memory_space_t* memory_space, uint32_t frame_number) {
    if (memory_space == NULL) return;
    if (frame_number < memory_space->frame_count) {
        memory_space->frame_bitmap[frame_number] = true;
    }
}

void free_frame(real_memory_space_t* memory_space, uint32_t frame_number) {
    if (memory_space == NULL) return;
    if (frame_number < memory_space->frame_count) {
        memory_space->frame_bitmap[frame_number] = false;
    }
}

uint32_t find_free_frame(real_memory_space_t* memory_space) {
    if (memory_space == NULL) return UINT32_MAX;
    
    uint32_t free_frame = UINT32_MAX;
    
    for (uint32_t i = 0; i < memory_space->frame_count; i++) {
        if (!memory_space->frame_bitmap[i]) {
            free_frame = i;
            break;
        }
    }
    
    return free_frame;
}

uint32_t get_available_frames_count(real_memory_space_t* memory_space) {
    if (memory_space == NULL) return 0;
    
    uint32_t available_count = 0;
    
    for (uint32_t i = 0; i < memory_space->frame_count; i++) {
        if (!memory_space->frame_bitmap[i]) {
            available_count++;
        }
    }
    
    return available_count;
}
