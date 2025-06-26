#ifndef REAL_SPACE_H
#define REAL_SPACE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <commons/log.h>

// Estructura para representar el espacio contiguo de memoria de usuario
typedef struct {
    void* memory_space;           // Puntero al espacio contiguo de memoria
    uint32_t total_size;          // Tamaño total de la memoria
    uint32_t page_size;           // Tamaño de cada página
    uint32_t frame_count;         // Cantidad total de marcos
    bool* frame_bitmap;           // Bitmap para marcos libres/ocupados
    pthread_mutex_t memory_mutex; // Mutex para acceso concurrente
} real_memory_space_t;

// Funciones para manejo del espacio de memoria real
real_memory_space_t* create_real_memory_space(uint32_t total_size, uint32_t page_size);
void destroy_real_memory_space(real_memory_space_t* memory_space);

// Funciones para acceso a memoria
bool read_memory_byte(real_memory_space_t* memory_space, uint32_t physical_address, uint8_t* value, t_log* logger);
bool write_memory_byte(real_memory_space_t* memory_space, uint32_t physical_address, uint8_t value, t_log* logger);
bool read_memory_page(real_memory_space_t* memory_space, uint32_t frame_number, void* buffer, t_log* logger);
bool write_memory_page(real_memory_space_t* memory_space, uint32_t frame_number, const void* data, t_log* logger);

// Funciones para manejo de marcos
uint32_t get_frame_start_address(uint32_t frame_number, uint32_t page_size);
uint32_t get_frame_from_address(uint32_t physical_address, uint32_t page_size);
bool is_valid_physical_address(real_memory_space_t* memory_space, uint32_t physical_address);

#endif // REAL_SPACE_H