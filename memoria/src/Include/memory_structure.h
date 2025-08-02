#ifndef MEMORY_STRUCTURE_H
#define MEMORY_STRUCTURE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include "Structure/PageTables.h"
#include "Structure/RealSpace.h"
#include "Structure/SwapMemory.h"
#include "Lists/memoryMetrics.h"
#include "memory_config.h"
#include "memory_instructions.h"

// Estructura principal del módulo de memoria
typedef struct {
    // Configuración
    t_memory_config* config;
    
    // Estructuras de memoria
    real_memory_space_t* real_memory;
    swap_memory_t* swap_memory;
    
    // Lista de tablas de páginas por proceso
    t_list* process_tables;
    
    // Lista de métricas por proceso
    t_list* process_metrics;
    
    // Logger
    t_log* logger;
    
    // Mutex para acceso concurrente
    pthread_mutex_t memory_mutex;
    
    // Estado del servidor
    bool server_running;
    int server_socket;
    
} memory_module_t;

// Funciones principales del módulo de memoria
memory_module_t* create_memory_module(const char* config_path, t_log* logger);
void destroy_memory_module(memory_module_t* memory_module);

// Funciones para manejo de procesos
bool init_process(memory_module_t* memory_module, uint32_t pid, uint32_t process_size, const char* pseudocode_path, t_log* logger);
bool suspend_process(memory_module_t* memory_module, uint32_t pid, t_log* logger);
bool desuspend_process(memory_module_t* memory_module, uint32_t pid, t_log* logger);
bool finish_process(memory_module_t* memory_module, uint32_t pid, t_log* logger);

// Funciones para acceso a memoria
uint32_t access_page_table(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, t_log* logger);
bool read_memory(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, uint8_t* value, t_log* logger);
bool write_memory(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, uint8_t value, t_log* logger);
bool read_memory_address(memory_module_t* memory_module, uint32_t pid, uint32_t address, uint32_t size, void* buffer, t_log* logger);
bool write_memory_page_virtual(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, const void* data, t_log* logger);
bool write_memory_buffer_virtual(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, const void* data, uint32_t size, t_log* logger);
void simulate_swap_with_hardcoded_data(const char* test_name, const char* swap_path, t_log* logger);


// Funciones para memory dump
bool create_memory_dump(memory_module_t* memory_module, uint32_t pid, t_log* logger);

// Funciones para manejo de instrucciones
bool get_instruction(memory_module_t* memory_module, uint32_t pid, uint32_t pc, void* instruction_buffer, t_log* logger);

// Funciones auxiliares
process_page_tables_t* find_process_tables(memory_module_t* memory_module, uint32_t pid);
uint32_t get_page_number(uint32_t virtual_address, uint32_t page_size);
uint32_t get_page_offset(uint32_t virtual_address, uint32_t page_size);

#endif // MEMORY_STRUCTURE_H 