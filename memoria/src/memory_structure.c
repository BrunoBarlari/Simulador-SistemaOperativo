#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <pthread.h>
#include <time.h>
#include <sys/stat.h>
#include <commons/log.h>
#include <commons/collections/list.h>
#include "Include/memory_structure.h"
#include "Include/memory_config.h"
#include "Include/memory_instructions.h"

memory_module_t* create_memory_module(const char* config_path, t_log* logger) {
    memory_module_t* memory_module = malloc(sizeof(memory_module_t));
    if (memory_module == NULL) {
        log_error(logger, "Error al alocar memoria para el módulo de memoria");
        return NULL;
    }
    
    // Cargar configuración
    memory_module->config = cargar_configuracion_memoria(config_path, logger);
    if (memory_module->config == NULL) {
        log_error(logger, "Error al cargar configuración del módulo de memoria");
        free(memory_module);
        return NULL;
    }
    
    memory_module->logger = logger;
    
    // Convertir configuración a valores numéricos
    uint32_t total_memory = atoi(memory_module->config->TAM_MEMORIA);
    uint32_t page_size = atoi(memory_module->config->TAM_PAGINA);
    uint32_t entries_per_table = atoi(memory_module->config->ENTRADAS_POR_TABLA);
    uint32_t levels = atoi(memory_module->config->CANTIDAD_NIVELES);
    
    // Crear espacio de memoria real
    memory_module->real_memory = create_real_memory_space(total_memory, page_size);
    if (memory_module->real_memory == NULL) {
        log_error(logger, "Error al crear espacio de memoria real");
        destruir_configuracion_memoria(memory_module->config);
        free(memory_module);
        return NULL;
    }
    
    // Inicializar bitmap de marcos
    uint32_t frame_count = total_memory / page_size;
    init_frame_bitmap(frame_count);
    
    // Crear archivo SWAP
    memory_module->swap_memory = create_swap_memory(memory_module->config->PATH_SWAPFILE, 1000); // Máximo 1000 entradas
    if (memory_module->swap_memory == NULL) {
        log_error(logger, "Error al crear archivo SWAP");
        destroy_real_memory_space(memory_module->real_memory);
        destruir_configuracion_memoria(memory_module->config);
        free(memory_module);
        return NULL;
    }
    
    // Crear listas
    memory_module->process_tables = list_create();
    memory_module->process_metrics = list_create();
    
    // Inicializar mutex
    if (pthread_mutex_init(&memory_module->memory_mutex, NULL) != 0) {
        log_error(logger, "Error al inicializar mutex del módulo de memoria");
        destroy_swap_memory(memory_module->swap_memory);
        destroy_real_memory_space(memory_module->real_memory);
        destruir_configuracion_memoria(memory_module->config);
        free(memory_module);
        return NULL;
    }
    
    // Inicializar estado del servidor
    memory_module->server_running = false;
    memory_module->server_socket = -1;
    
    log_info(logger, "Módulo de memoria creado exitosamente");
    log_info(logger, "Memoria total: %u bytes, Tamaño de página: %u bytes", total_memory, page_size);
    log_info(logger, "Entradas por tabla: %u, Niveles: %u", entries_per_table, levels);
    
    return memory_module;
}

void destroy_memory_module(memory_module_t* memory_module) {
    if (memory_module == NULL) return;
    
    log_info(memory_module->logger, "Destruyendo módulo de memoria...");
    
    // Liberar tablas de páginas de todos los procesos
    for (int i = 0; i < list_size(memory_module->process_tables); i++) {
        process_page_tables_t* tables = list_get(memory_module->process_tables, i);
        destroy_process_page_tables(tables);
    }
    list_destroy(memory_module->process_tables);
    
    // Liberar métricas de todos los procesos
    for (int i = 0; i < list_size(memory_module->process_metrics); i++) {
        ProcessMetrics* metrics = list_get(memory_module->process_metrics, i);
        free(metrics);
    }
    list_destroy(memory_module->process_metrics);
    
    // Destruir estructuras de memoria
    destroy_swap_memory(memory_module->swap_memory);
    destroy_real_memory_space(memory_module->real_memory);
    destroy_frame_bitmap();
    
    // Destruir mutex
    pthread_mutex_destroy(&memory_module->memory_mutex);
    
    // Liberar configuración
    destruir_configuracion_memoria(memory_module->config);
    
    free(memory_module);
    log_info(memory_module->logger, "Módulo de memoria destruido");
}

bool init_process(memory_module_t* memory_module, uint32_t pid, uint32_t process_size, t_log* logger) {
    if (memory_module == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    // Verificar si el proceso ya existe
    if (find_process_tables(memory_module, pid) != NULL) {
        log_warning(logger, "Proceso %u ya existe en memoria", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Calcular cuántos marcos necesita el proceso
    uint32_t page_size = atoi(memory_module->config->TAM_PAGINA);
    uint32_t required_frames = (process_size + page_size - 1) / page_size; // Redondear hacia arriba
    
    // Verificar si hay suficientes marcos libres
    uint32_t available_frames = 0;
    for (uint32_t i = 0; i < memory_module->real_memory->frame_count; i++) {
        if (!is_frame_allocated(i)) {
            available_frames++;
        }
    }
    
    if (available_frames < required_frames) {
        log_error(logger, "No hay suficientes marcos libres para el proceso %u. Necesita: %u, Disponibles: %u", 
                 pid, required_frames, available_frames);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Crear tablas de páginas para el proceso
    uint32_t entries_per_table = atoi(memory_module->config->ENTRADAS_POR_TABLA);
    uint32_t levels = atoi(memory_module->config->CANTIDAD_NIVELES);
    
    process_page_tables_t* process_tables = create_process_page_tables(pid, levels, entries_per_table, page_size);
    if (process_tables == NULL) {
        log_error(logger, "Error al crear tablas de páginas para proceso %u", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Asignar marcos y configurar tablas de páginas
    for (uint32_t page = 0; page < required_frames; page++) {
        uint32_t frame = find_free_frame();
        if (frame == UINT32_MAX) {
            log_error(logger, "Error al asignar marco para página %u del proceso %u", page, pid);
            destroy_process_page_tables(process_tables);
            pthread_mutex_unlock(&memory_module->memory_mutex);
            return false;
        }
        
        uint32_t virtual_address = page * page_size;
        if (!set_page_table_entry(process_tables, virtual_address, frame, true, logger)) {
            log_error(logger, "Error al configurar entrada de tabla de páginas para proceso %u", pid);
            free_frame(frame);
            destroy_process_page_tables(process_tables);
            pthread_mutex_unlock(&memory_module->memory_mutex);
            return false;
        }
    }
    
    // Agregar tablas de páginas a la lista
    list_add(memory_module->process_tables, process_tables);
    
    // Crear métricas para el proceso
    ProcessMetrics* metrics = malloc(sizeof(ProcessMetrics));
    if (metrics == NULL) {
        log_error(logger, "Error al crear métricas para proceso %u", pid);
        destroy_process_page_tables(process_tables);
        list_remove(memory_module->process_tables, list_size(memory_module->process_tables) - 1);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    init_process_metrics(metrics, pid);
    list_add(memory_module->process_metrics, metrics);
    
    log_info(logger, "Proceso %u inicializado exitosamente. Marcos asignados: %u", pid, required_frames);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

bool suspend_process(memory_module_t* memory_module, uint32_t pid, t_log* logger) {
    if (memory_module == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para suspender", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    uint32_t page_size = atoi(memory_module->config->TAM_PAGINA);
    uint32_t pages_suspended = 0;
    
    // Recorrer todas las páginas del proceso y escribirlas en SWAP
    // Nota: Esta es una implementación simplificada. En una implementación real,
    // necesitaríamos recorrer todas las entradas de las tablas de páginas
    
    // Por simplicidad, asumimos que el proceso tiene páginas consecutivas
    // desde la dirección virtual 0
    uint32_t max_pages = 1000; // Límite arbitrario para evitar bucle infinito
    
    for (uint32_t page = 0; page < max_pages; page++) {
        uint32_t virtual_address = page * page_size;
        page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger);
        
        if (entry == NULL) {
            // No hay más páginas para este proceso
            break;
        }
        
        if (entry->present) {
            // Leer página de memoria y escribir en SWAP
            void* page_data = malloc(page_size);
            if (page_data == NULL) {
                log_error(logger, "Error al alocar memoria para página %u del proceso %u", page, pid);
                continue;
            }
            
            if (read_memory_page(memory_module->real_memory, entry->frame_number, page_data, logger)) {
                if (write_page_to_swap(memory_module->swap_memory, pid, page, page_data, page_size, logger)) {
                    // Marcar página como no presente y liberar marco
                    entry->present = false;
                    entry->swap_offset = 0; // En una implementación real, guardaríamos el offset real
                    free_frame(entry->frame_number);
                    pages_suspended++;
                }
            }
            
            free(page_data);
        }
    }
    
    log_info(logger, "Proceso %u suspendido. Páginas escritas en SWAP: %u", pid, pages_suspended);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

bool desuspend_process(memory_module_t* memory_module, uint32_t pid, t_log* logger) {
    if (memory_module == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para des-suspender", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    uint32_t page_size = atoi(memory_module->config->TAM_PAGINA);
    uint32_t pages_restored = 0;
    
    // Recorrer todas las páginas del proceso y restaurarlas desde SWAP
    uint32_t max_pages = 1000; // Límite arbitrario
    
    for (uint32_t page = 0; page < max_pages; page++) {
        uint32_t virtual_address = page * page_size;
        page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger);
        
        if (entry == NULL) {
            break;
        }
        
        if (!entry->present) {
            // Buscar marco libre
            uint32_t frame = find_free_frame();
            if (frame == UINT32_MAX) {
                log_error(logger, "No hay marcos libres para restaurar proceso %u", pid);
                break;
            }
            
            // Leer página desde SWAP
            void* page_data = malloc(page_size);
            if (page_data == NULL) {
                log_error(logger, "Error al alocar memoria para restaurar página %u del proceso %u", page, pid);
                free_frame(frame);
                continue;
            }
            
            if (read_page_from_swap(memory_module->swap_memory, pid, page, page_data, page_size, logger)) {
                if (write_memory_page(memory_module->real_memory, frame, page_data, logger)) {
                    // Actualizar entrada de tabla de páginas
                    entry->frame_number = frame;
                    entry->present = true;
                    entry->dirty = false;
                    pages_restored++;
                }
            }
            
            free(page_data);
        }
    }
    
    log_info(logger, "Proceso %u des-suspendido. Páginas restauradas: %u", pid, pages_restored);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

bool finish_process(memory_module_t* memory_module, uint32_t pid, t_log* logger) {
    if (memory_module == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    // Encontrar y remover tablas de páginas
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para finalizar", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Liberar marcos de memoria
    uint32_t page_size = atoi(memory_module->config->TAM_PAGINA);
    uint32_t frames_freed = 0;
    
    uint32_t max_pages = 1000;
    for (uint32_t page = 0; page < max_pages; page++) {
        uint32_t virtual_address = page * page_size;
        page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger);
        
        if (entry == NULL) break;
        
        if (entry->present) {
            free_frame(entry->frame_number);
            frames_freed++;
        }
    }
    
    // Remover de SWAP
    remove_process_from_swap(memory_module->swap_memory, pid, logger);
    
    // Logear métricas antes de remover
    ProcessMetrics* metrics = NULL;
    for (int i = 0; i < list_size(memory_module->process_metrics); i++) {
        ProcessMetrics* m = list_get(memory_module->process_metrics, i);
        if (m->pid == pid) {
            metrics = m;
            read_process_metrics(metrics, logger);
            break;
        }
    }
    
    // Remover de las listas
    for (int i = 0; i < list_size(memory_module->process_tables); i++) {
        process_page_tables_t* tables = list_get(memory_module->process_tables, i);
        if (tables->pid == pid) {
            destroy_process_page_tables(tables);
            list_remove(memory_module->process_tables, i);
            break;
        }
    }
    
    for (int i = 0; i < list_size(memory_module->process_metrics); i++) {
        ProcessMetrics* m = list_get(memory_module->process_metrics, i);
        if (m->pid == pid) {
            free(m);
            list_remove(memory_module->process_metrics, i);
            break;
        }
    }
    
    log_info(logger, "Proceso %u finalizado. Marcos liberados: %u", pid, frames_freed);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

uint32_t access_page_table(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, t_log* logger) {
    if (memory_module == NULL) return 0;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para acceso a tabla de páginas", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return 0;
    }
    
    // Actualizar métricas
    ProcessMetrics* metrics = NULL;
    for (int i = 0; i < list_size(memory_module->process_metrics); i++) {
        ProcessMetrics* m = list_get(memory_module->process_metrics, i);
        if (m->pid == pid) {
            metrics = m;
            break;
        }
    }
    
    if (metrics != NULL) {
        update_metric(metrics, "page_table_accesses", 1);
    }
    
    // Traducir dirección virtual a física
    uint32_t physical_address = translate_virtual_address(process_tables, virtual_address, logger);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return physical_address;
}

bool read_memory(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, uint8_t* value, t_log* logger) {
    if (memory_module == NULL || value == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para lectura de memoria", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Traducir dirección virtual a física
    uint32_t physical_address = translate_virtual_address(process_tables, virtual_address, logger);
    if (physical_address == 0) {
        log_error(logger, "Error al traducir dirección virtual %u para proceso %u", virtual_address, pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Leer valor de memoria
    bool success = read_memory_byte(memory_module->real_memory, physical_address, value, logger);
    
    // Actualizar métricas
    if (success) {
        ProcessMetrics* metrics = NULL;
        for (int i = 0; i < list_size(memory_module->process_metrics); i++) {
            ProcessMetrics* m = list_get(memory_module->process_metrics, i);
            if (m->pid == pid) {
                metrics = m;
                break;
            }
        }
        
        if (metrics != NULL) {
            update_metric(metrics, "read", 1);
        }
    }
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return success;
}

bool write_memory(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, uint8_t value, t_log* logger) {
    if (memory_module == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para escritura de memoria", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Traducir dirección virtual a física
    uint32_t physical_address = translate_virtual_address(process_tables, virtual_address, logger);
    if (physical_address == 0) {
        log_error(logger, "Error al traducir dirección virtual %u para proceso %u", virtual_address, pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Escribir valor en memoria
    bool success = write_memory_byte(memory_module->real_memory, physical_address, value, logger);
    
    // Marcar página como dirty
    if (success) {
        page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger);
        if (entry != NULL) {
            entry->dirty = true;
        }
        
        // Actualizar métricas
        ProcessMetrics* metrics = NULL;
        for (int i = 0; i < list_size(memory_module->process_metrics); i++) {
            ProcessMetrics* m = list_get(memory_module->process_metrics, i);
            if (m->pid == pid) {
                metrics = m;
                break;
            }
        }
        
        if (metrics != NULL) {
            update_metric(metrics, "written", 1);
        }
    }
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return success;
}

bool read_memory_page_virtual(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, void* buffer, t_log* logger) {
    if (memory_module == NULL || buffer == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para lectura de página", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Obtener número de marco
    page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger);
    if (entry == NULL || !entry->present) {
        log_error(logger, "Página no presente para proceso %u en dirección %u", pid, virtual_address);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Leer página completa
    bool success = read_memory_page(memory_module->real_memory, entry->frame_number, buffer, logger);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return success;
}

bool write_memory_page_virtual(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, const void* data, t_log* logger) {
    if (memory_module == NULL || data == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para escritura de página", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Obtener número de marco
    page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger);
    if (entry == NULL || !entry->present) {
        log_error(logger, "Página no presente para proceso %u en dirección %u", pid, virtual_address);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Escribir página completa
    bool success = write_memory_page(memory_module->real_memory, entry->frame_number, data, logger);
    
    // Marcar página como dirty
    if (success) {
        entry->dirty = true;
    }
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return success;
}

bool create_memory_dump(memory_module_t* memory_module, uint32_t pid, t_log* logger) {
    if (memory_module == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para memory dump", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Crear nombre de archivo con timestamp
    time_t now = time(NULL);
    struct tm* timeinfo = localtime(&now);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y%m%d-%H%M%S", timeinfo);
    
    char filename[256];
    snprintf(filename, sizeof(filename), "%s%d-%s.dmp", 
             memory_module->config->DUMP_PATH, pid, timestamp);
    
    // Crear directorio si no existe
    char* last_slash = strrchr(filename, '/');
    if (last_slash != NULL) {
        *last_slash = '\0';
        mkdir(filename, 0755);
        *last_slash = '/';
    }
    
    FILE* dump_file = fopen(filename, "wb");
    if (dump_file == NULL) {
        log_error(logger, "Error al crear archivo de dump: %s", filename);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    uint32_t page_size = atoi(memory_module->config->TAM_PAGINA);
    uint32_t total_size = 0;
    
    // Escribir todas las páginas del proceso
    uint32_t max_pages = 1000;
    for (uint32_t page = 0; page < max_pages; page++) {
        uint32_t virtual_address = page * page_size;
        page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger);
        
        if (entry == NULL) break;
        
        void* page_data = malloc(page_size);
        if (page_data == NULL) {
            log_error(logger, "Error al alocar memoria para dump de página %u", page);
            continue;
        }
        
        if (entry->present) {
            // Leer página de memoria
            if (read_memory_page(memory_module->real_memory, entry->frame_number, page_data, logger)) {
                fwrite(page_data, 1, page_size, dump_file);
                total_size += page_size;
            }
        } else {
            // Leer página desde SWAP
            if (read_page_from_swap(memory_module->swap_memory, pid, page, page_data, page_size, logger)) {
                fwrite(page_data, 1, page_size, dump_file);
                total_size += page_size;
            }
        }
        
        free(page_data);
    }
    
    fclose(dump_file);
    
    log_info(logger, "Memory dump creado: %s (Tamaño: %u bytes)", filename, total_size);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

bool get_instruction(memory_module_t* memory_module, uint32_t pid, uint32_t pc, void* instruction_buffer, t_log* logger) {
    if (memory_module == NULL || instruction_buffer == NULL) return false;
    
    // Esta función debería leer la instrucción desde el archivo de pseudocódigo
    // Por simplicidad, aquí solo simulamos la lectura
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    // Actualizar métricas
    ProcessMetrics* metrics = NULL;
    for (int i = 0; i < list_size(memory_module->process_metrics); i++) {
        ProcessMetrics* m = list_get(memory_module->process_metrics, i);
        if (m->pid == pid) {
            metrics = m;
            break;
        }
    }
    
    if (metrics != NULL) {
        update_metric(metrics, "instructions_asked", 1);
    }
    
    // Simular instrucción (en una implementación real, leeríamos del archivo)
    Instruction* instruction = (Instruction*)instruction_buffer;
    snprintf(instruction->operation, sizeof(instruction->operation), "NOOP");
    strcpy(instruction->operand1, "");
    instruction->operand2 = 0;
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

process_page_tables_t* find_process_tables(memory_module_t* memory_module, uint32_t pid) {
    if (memory_module == NULL) return NULL;
    
    for (int i = 0; i < list_size(memory_module->process_tables); i++) {
        process_page_tables_t* tables = list_get(memory_module->process_tables, i);
        if (tables->pid == pid) {
            return tables;
        }
    }
    
    return NULL;
}

uint32_t get_page_number(uint32_t virtual_address, uint32_t page_size) {
    return virtual_address / page_size;
}

uint32_t get_page_offset(uint32_t virtual_address, uint32_t page_size) {
    return virtual_address % page_size;
} 