#ifndef SWAP_MEMORY_H
#define SWAP_MEMORY_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <pthread.h>
#include <commons/log.h>

// Estructura para representar una entrada en SWAP
typedef struct {
    uint32_t pid;                 // ID del proceso
    uint32_t page_number;         // Número de página del proceso
    uint32_t offset;              // Offset en el archivo SWAP
    uint32_t size;                // Tamaño de la página
    bool is_valid;                // Si la entrada es válida
} swap_entry_t;

typedef struct {
    char* swap_file_path;         // Ruta al archivo SWAP
    FILE* swap_file;              // Archivo SWAP
    uint32_t total_size;          // Tamaño total del archivo
    uint32_t used_size;           // Tamaño usado
    uint32_t block_size;          // Tamaño de cada bloque de SWAP
    uint32_t total_blocks;        // Cantidad total de bloques
    bool* block_bitmap;           // Bitmap para bloques libres/ocupados
    swap_entry_t* entries;        // Array de entradas de SWAP
    uint32_t entry_count;         // Cantidad de entradas
    uint32_t max_entries;         // Máxima cantidad de entradas
    pthread_mutex_t swap_mutex;   // Mutex para acceso concurrente
} swap_memory_t;

// Funciones para manejo del archivo SWAP
swap_memory_t* create_swap_memory(const char* file_path, uint32_t total_swap_size, uint32_t page_size, uint32_t max_entries, t_log* logger);
void destroy_swap_memory(swap_memory_t* swap_memory);

// Funciones para operaciones de SWAP
bool write_page_to_swap(swap_memory_t* swap_memory, uint32_t pid, uint32_t page_number, const void* page_data, uint32_t page_size, int swap_delay, t_log* logger);
bool read_page_from_swap(swap_memory_t* swap_memory, uint32_t pid, uint32_t page_number, void* page_data, uint32_t page_size, int swap_delay, t_log* logger);
bool remove_page_from_swap(swap_memory_t* swap_memory, uint32_t pid, uint32_t page_number, t_log* logger);

// Funciones para gestión de entradas
swap_entry_t* find_swap_entry(swap_memory_t* swap_memory, uint32_t pid, uint32_t page_number);
uint32_t allocate_swap_space(swap_memory_t* swap_memory, uint32_t size);
void free_swap_space(swap_memory_t* swap_memory, uint32_t offset, uint32_t size);

// Funciones para limpieza de procesos
void remove_process_from_swap(swap_memory_t* swap_memory, uint32_t pid, t_log* logger);

// Funciones auxiliares para gestión de bloques
uint32_t get_available_blocks_count(swap_memory_t* swap_memory);
bool is_block_allocated(swap_memory_t* swap_memory, uint32_t block_number);
void allocate_blocks(swap_memory_t* swap_memory, uint32_t start_block, uint32_t block_count);
void free_blocks(swap_memory_t* swap_memory, uint32_t start_block, uint32_t block_count);

// Semaforo para abrirel swapfile

#endif // SWAP_MEMORY_H