#ifndef PAGE_TABLES_H
#define PAGE_TABLES_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <commons/log.h>
#include "../memory_instructions.h"

// Estructura para una entrada de tabla de páginas
typedef struct {
    uint32_t frame_number;    // Número de marco en memoria física
    bool present;             // Si la página está en memoria
    bool dirty;               // Si la página ha sido modificada
    uint32_t swap_offset;     // Offset en el archivo SWAP si no está presente
} page_table_entry_t;

// Estructura para una tabla de páginas de cualquier nivel
typedef struct page_table {
    page_table_entry_t* entries;  // Array de entradas
    uint32_t entry_count;         // Cantidad de entradas por tabla
    struct page_table** subtables; // Subtables para niveles jerárquicos
    bool is_leaf;                 // Si es tabla de nivel más bajo
} page_table_t;

// Estructura para manejar las tablas de páginas de un proceso
typedef struct {
    uint32_t pid;                 // ID del proceso
    page_table_t* root_table;     // Tabla raíz (nivel más alto)
    uint32_t levels;              // Cantidad de niveles de paginación
    uint32_t entries_per_table;   // Entradas por tabla
    uint32_t page_size;           // Tamaño de página
    Instruction* instructions;    // Array para guardar las instrucciones leídas
    int num_instructions;         // La cantidad de instrucciones en ese array
    uint32_t process_size;

} process_page_tables_t;

// Funciones para manejo de tablas de páginas
page_table_t* create_page_table(uint32_t entry_count, bool is_leaf);
void destroy_page_table(page_table_t* table, uint32_t levels);
process_page_tables_t* create_process_page_tables(uint32_t pid, uint32_t levels, uint32_t entries_per_table, uint32_t page_size);
void destroy_process_page_tables(process_page_tables_t* process_tables);

// Funciones para acceso a tablas de páginas
uint32_t translate_virtual_address(process_page_tables_t* tables, uint32_t virtual_address, int memory_delay, t_log* logger);
bool set_page_table_entry(process_page_tables_t* tables, uint32_t virtual_address, uint32_t frame_number, bool present, t_log* logger);
page_table_entry_t* get_page_table_entry(process_page_tables_t* tables, uint32_t virtual_address, t_log* logger);

// Función para recorrer recursivamente las tablas de páginas
void traverse_page_tables(page_table_t* table, void (*callback_function)(page_table_entry_t*));

// Función para recorrer recursivamente las tablas de páginas con número de página virtual
void traverse_page_tables_with_vpn(page_table_t* table, uint32_t base_vpn, uint32_t entries_per_table, uint32_t current_level, uint32_t total_levels, void (*callback_function)(page_table_entry_t*, uint32_t));

// Función para recorrer recursivamente todas las entradas de las tablas de páginas (presentes y no presentes)
void traverse_page_tables_all_entries(page_table_t* table, void (*callback_function)(page_table_entry_t*));

// Función para recorrer recursivamente todas las entradas con número de página virtual
void traverse_page_tables_all_entries_with_vpn(page_table_t* table, uint32_t base_vpn, uint32_t entries_per_table, uint32_t current_level, uint32_t total_levels, void (*callback_function)(page_table_entry_t*, uint32_t));

// Funciones auxiliares
void get_virtual_address_indices(uint32_t virtual_address, uint32_t page_size, uint32_t entries_per_table, uint32_t levels, uint32_t* indices);

page_table_entry_t* get_page_table_entry_by_frame(process_page_tables_t* tables, uint32_t frame_number, t_log* logger);

#endif // PAGE_TABLES_H