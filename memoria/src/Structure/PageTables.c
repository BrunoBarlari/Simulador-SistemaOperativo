#include "../Include/Structure/PageTables.h"
#include <string.h>
#include <pthread.h>

page_table_t* create_page_table(uint32_t entry_count, bool is_leaf) {
    page_table_t* table = malloc(sizeof(page_table_t));
    if (table == NULL) return NULL;
    
    table->entry_count = entry_count;
    table->is_leaf = is_leaf;
    
    if (is_leaf) {
        // Tabla de nivel más bajo - tiene entradas de página
        table->entries = calloc(entry_count, sizeof(page_table_entry_t));
        table->subtables = NULL;
        
        // Inicializar entradas
        for (uint32_t i = 0; i < entry_count; i++) {
            table->entries[i].frame_number = 0;
            table->entries[i].present = false; // modificado para que las entradas estén presentes por defecto (sujeto a cambios)
            table->entries[i].dirty = false;
            table->entries[i].swap_offset = 0;
        }
    } else {
        // Tabla de nivel intermedio - tiene subtables
        table->entries = NULL;
        table->subtables = calloc(entry_count, sizeof(page_table_t*));
        
        // Inicializar subtables como NULL
        for (uint32_t i = 0; i < entry_count; i++) {
            table->subtables[i] = NULL;
        }
    }
    
    return table;
}

void destroy_page_table(page_table_t* table, uint32_t levels) {
    if (table == NULL) return;
    
    if (table->is_leaf) {
        // Liberar entradas de página
        if (table->entries != NULL) {
            free(table->entries);
        }
    } else {
        // Liberar subtables recursivamente
        if (table->subtables != NULL) {
            for (uint32_t i = 0; i < table->entry_count; i++) {
                if (table->subtables[i] != NULL) {
                    destroy_page_table(table->subtables[i], levels - 1);
                }
            }
            free(table->subtables);
        }
    }
    
    free(table);
}

process_page_tables_t* create_process_page_tables(uint32_t pid, uint32_t levels, uint32_t entries_per_table, uint32_t page_size) {
    process_page_tables_t* process_tables = malloc(sizeof(process_page_tables_t));
    if (process_tables == NULL) return NULL;
    
    process_tables->pid = pid;
    process_tables->levels = levels;
    process_tables->entries_per_table = entries_per_table;
    process_tables->page_size = page_size;
    
    // Inicializar campos de instrucciones
    process_tables->instructions = NULL;
    process_tables->num_instructions = 0;
    
    // Crear tabla raíz (nivel más alto)
    process_tables->root_table = create_page_table(entries_per_table, levels == 1);
    
    return process_tables;
}



void destroy_process_page_tables(process_page_tables_t* process_tables) {
    if (process_tables == NULL) return;
    
    if (process_tables->root_table != NULL) {
        destroy_page_table(process_tables->root_table, process_tables->levels);
    }
    
    // Liberar array de instrucciones
    if (process_tables->instructions != NULL) {
        free(process_tables->instructions);
    }
    
    free(process_tables);
}

// Función auxiliar para obtener índices de una dirección virtual
void get_virtual_address_indices(uint32_t virtual_address, uint32_t page_size, uint32_t entries_per_table, uint32_t levels, uint32_t* indices) {
    uint32_t page_number = virtual_address / page_size;
    uint32_t bits_per_level = 0;
    uint32_t temp = entries_per_table;
    while (temp > 1) {
        bits_per_level++;
        temp >>= 1;
    }
    
    uint32_t mask = (1 << bits_per_level) - 1;
    
    for (uint32_t i = 0; i < levels; i++) {
        // >>> LÍNEA A MODIFICAR <<<
        // Usa 'page_number' para los cálculos, no 'virtual_address'.
        indices[i] = (page_number >> (bits_per_level * (levels - 1 - i))) & mask;
    }
}

uint32_t translate_virtual_address(process_page_tables_t* tables, uint32_t virtual_address, int memory_delay, t_log* logger) {
    if (tables == NULL || tables->root_table == NULL) {
        log_error(logger, "Tablas de páginas inválidas");
        return 0;
    }
    
    uint32_t indices[32]; // Máximo 32 niveles
    get_virtual_address_indices(virtual_address, tables->page_size, tables->entries_per_table, tables->levels, indices);
    
    page_table_t* current_table = tables->root_table;
    
    // Navegar por los niveles de tablas
    for (uint32_t level = 0; level < tables->levels - 1; level++) {
        //usleep(memory_delay*1000);

        uint32_t index = indices[level];
        
        if (index >= current_table->entry_count) {
            log_error(logger, "Índice de tabla inválido: %u >= %u", index, current_table->entry_count);
            return 0;
        }
        
        if (current_table->subtables[index] == NULL) {
            log_error(logger, "Subtabla no existe en nivel %u, índice %u", level, index);
            return 0;
        }
        
        current_table = current_table->subtables[index];
    }
    
    // Llegamos a la tabla de nivel más bajo
    //usleep(memory_delay*1000);

    uint32_t final_index = indices[tables->levels - 1];
    
    if (final_index >= current_table->entry_count) {
        log_error(logger, "Índice final inválido: %u >= %u", final_index, current_table->entry_count);
        return 0;
    }
    
    page_table_entry_t* entry = &current_table->entries[final_index];
    
    if (!entry->present) {
        log_error(logger, "Página no presente en memoria");
        return 0;
    }
    
    // Calcular dirección física
    uint32_t page_offset = virtual_address % tables->page_size;
    uint32_t physical_address = (entry->frame_number * tables->page_size) + page_offset;
    
    return physical_address;
}

bool set_page_table_entry(process_page_tables_t* tables, uint32_t virtual_address, uint32_t frame_number, bool present, t_log* logger) {
    if (tables == NULL || tables->root_table == NULL) {
        log_error(logger, "Tablas de páginas inválidas");
        return false;
    }
    
    uint32_t indices[32];
    get_virtual_address_indices(virtual_address, tables->page_size, tables->entries_per_table, tables->levels, indices);
    
    page_table_t* current_table = tables->root_table;
    
    // Navegar por los niveles de tablas, creando subtables si es necesario
    for (uint32_t level = 0; level < tables->levels - 1; level++) {
        uint32_t index = indices[level];
        
        if (index >= current_table->entry_count) {
            log_error(logger, "Índice de tabla inválido: %u >= %u", index, current_table->entry_count);
            return false;
        }
        
        if (current_table->subtables[index] == NULL) {
            // Crear nueva subtabla
            current_table->subtables[index] = create_page_table(tables->entries_per_table, level == tables->levels - 2);
            if (current_table->subtables[index] == NULL) {
                log_error(logger, "Error al crear subtabla en nivel %u", level);
                return false;
            }
        }
        
        current_table = current_table->subtables[index];
    }
    
    // Llegamos a la tabla de nivel más bajo
    uint32_t final_index = indices[tables->levels - 1];
    
    if (final_index >= current_table->entry_count) {
        log_error(logger, "Índice final inválido: %u >= %u", final_index, current_table->entry_count);
        return false;
    }
    
    page_table_entry_t* entry = &current_table->entries[final_index];
    entry->frame_number = frame_number;
    entry->present = present;
    entry->dirty = false;
    entry->swap_offset = 0;
    
    return true;
}

page_table_entry_t* get_page_table_entry(process_page_tables_t* tables, uint32_t virtual_address, t_log* logger) {
    if (tables == NULL || tables->root_table == NULL) {
        log_error(logger, "Tablas de páginas inválidas");
        return NULL;
    }
    
    uint32_t indices[32];
    get_virtual_address_indices(virtual_address, tables->page_size, tables->entries_per_table, tables->levels, indices);
    
    page_table_t* current_table = tables->root_table;
    
    // Navegar por los niveles de tablas
    for (uint32_t level = 0; level < tables->levels - 1; level++) {
        uint32_t index = indices[level];
        //usleep(1000*retardo_memoria);
        
        if (index >= current_table->entry_count) {
            log_error(logger, "Índice de tabla inválido: %u >= %u", index, current_table->entry_count);
            return NULL;
        }
        
        if (current_table->subtables[index] == NULL) {
            log_error(logger, "Subtabla no existe en nivel %u, índice %u", level, index);
            return NULL;
        }
        
        current_table = current_table->subtables[index];
    }
    
    // Llegamos a la tabla de nivel más bajo
    uint32_t final_index = indices[tables->levels - 1];
    
    if (final_index >= current_table->entry_count) {
        log_error(logger, "Índice final inválido: %u >= %u", final_index, current_table->entry_count);
        return NULL;
    }
    
    return &current_table->entries[final_index];
}

// Función auxiliar para recorrer recursivamente las tablas de páginas
void traverse_page_tables(page_table_t* table, void (*callback_function)(page_table_entry_t*)) {
    if (table == NULL || callback_function == NULL) return;
    
    if (table->is_leaf) {
        // Tabla de nivel más bajo - recorrer entradas
        for (uint32_t i = 0; i < table->entry_count; i++) {
            if (table->entries[i].present) {
                callback_function(&table->entries[i]);
            }
        }
    } else {
        // Tabla de nivel intermedio - recorrer subtables recursivamente
        for (uint32_t i = 0; i < table->entry_count; i++) {
            if (table->subtables[i] != NULL) {
                traverse_page_tables(table->subtables[i], callback_function);
            }
        }
    }
}

// Función auxiliar para recorrer recursivamente todas las entradas de las tablas de páginas (presentes y no presentes)
void traverse_page_tables_all_entries(page_table_t* table, void (*callback_function)(page_table_entry_t*)) {
    if (table == NULL || callback_function == NULL) return;
    
    if (table->is_leaf) {
        // Tabla de nivel más bajo - recorrer todas las entradas
        for (uint32_t i = 0; i < table->entry_count; i++) {
            callback_function(&table->entries[i]);
        }
    } else {
        // Tabla de nivel intermedio - recorrer subtables recursivamente
        for (uint32_t i = 0; i < table->entry_count; i++) {
            if (table->subtables[i] != NULL) {
                traverse_page_tables_all_entries(table->subtables[i], callback_function);
            }
        }
    }
}

// Función auxiliar para recorrer recursivamente las tablas de páginas con número de página virtual
void traverse_page_tables_with_vpn(page_table_t* table, uint32_t base_vpn, uint32_t entries_per_table, uint32_t current_level, uint32_t total_levels, void (*callback_function)(page_table_entry_t*, uint32_t)) {
    if (table == NULL || callback_function == NULL) return;
    
    if (table->is_leaf) {
        // Tabla de nivel más bajo - recorrer entradas con número de página virtual
        for (uint32_t i = 0; i < table->entry_count; i++) {
            if (table->entries[i].present) {
                uint32_t virtual_page_number = base_vpn + i;
                callback_function(&table->entries[i], virtual_page_number);
            }
        }
    } else {
        // Tabla de nivel intermedio - recorrer subtables recursivamente
        for (uint32_t i = 0; i < table->entry_count; i++) {
            if (table->subtables[i] != NULL) {
                uint32_t new_base_vpn = base_vpn + (i * entries_per_table);
                traverse_page_tables_with_vpn(table->subtables[i], new_base_vpn, entries_per_table, current_level + 1, total_levels, callback_function);
            }
        }
    }
}

// Función auxiliar para recorrer recursivamente todas las entradas con número de página virtual
void traverse_page_tables_all_entries_with_vpn(page_table_t* table, uint32_t base_vpn, uint32_t entries_per_table, uint32_t current_level, uint32_t total_levels, void (*callback_function)(page_table_entry_t*, uint32_t)) {
    if (table == NULL || callback_function == NULL) return;
    
    if (table->is_leaf) {
        // Tabla de nivel más bajo - recorrer todas las entradas con número de página virtual
        for (uint32_t i = 0; i < table->entry_count; i++) {
            uint32_t virtual_page_number = base_vpn + i;
            callback_function(&table->entries[i], virtual_page_number);
        }
    } else {
        // Tabla de nivel intermedio - recorrer subtables recursivamentze
        for (uint32_t i = 0; i < table->entry_count; i++) {
            if (table->subtables[i] != NULL) {
                uint32_t new_base_vpn = base_vpn + (i * entries_per_table);
                traverse_page_tables_all_entries_with_vpn(table->subtables[i], new_base_vpn, entries_per_table, current_level + 1, total_levels, callback_function);
            }
        }
    }
}

// Funcion para obtener una entrada a partir del nro de frame

page_table_entry_t* get_page_table_entry_by_frame(process_page_tables_t* tables, uint32_t frame_number, t_log* logger) {
    if (tables == NULL || tables->root_table == NULL) {
        log_error(logger, "Tablas de páginas inválidas");
        return NULL;
    }
    
    page_table_entry_t* found_entry = NULL;
    
    // Función de callback para buscar la entrada por número de frame
    void find_entry_callback(page_table_entry_t* entry) {
        if (entry->frame_number == frame_number && entry->present) {
            found_entry = entry; // Encontramos la entrada
        }
    }
    
    // Recorrer todas las tablas de páginas
    traverse_page_tables(tables->root_table, find_entry_callback);
    
    return found_entry; // Retornar la entrada encontrada o NULL si no se encontró
}