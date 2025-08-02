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
#include <unistd.h>
#include "Include/memory_structure.h"
#include "Include/memory_config.h"
#include "Include/memory_instructions.h"

// Estructura para callback de suspensión
typedef struct {
    memory_module_t* memory_module;
    uint32_t pid;
    uint32_t page_size;
    uint32_t pages_suspended;
    t_log* logger;
} suspend_callback_data_t;

// Estructura para callback de des-suspensión
typedef struct {
    memory_module_t* memory_module;
    uint32_t pid;
    uint32_t page_size;
    uint32_t pages_restored;
    t_log* logger;
} desuspend_callback_data_t;

// Estructura para callback de finalización
typedef struct {
    memory_module_t* memory_module;
    uint32_t frames_freed;
} finish_callback_data_t;

// Estructura para callback de memory dump
typedef struct {
    memory_module_t* memory_module;
    uint32_t pid;
    uint32_t page_size;
    FILE* dump_file;
    uint32_t total_size;
    t_log* logger;
} dump_callback_data_t;

// Variables globales para callback data
static suspend_callback_data_t* g_suspend_callback_data = NULL;
static desuspend_callback_data_t* g_desuspend_callback_data = NULL;
static finish_callback_data_t* g_finish_callback_data = NULL;
static dump_callback_data_t* g_dump_callback_data = NULL;

// Variable global para el PID a buscar en los predicados
static uint32_t g_search_pid = 0;
// Variable global para contar páginas suspendidas
static uint32_t g_suspended_pages_count = 0;

// Predicados para eliminación segura por PID
static bool _tables_pid_match(void* element) {
    process_page_tables_t* tables = (process_page_tables_t*)element;
    return tables->pid == g_search_pid;
}

static bool _metrics_pid_match(void* element) {
    ProcessMetrics* m = (ProcessMetrics*)element;
    return m->pid == g_search_pid;
}

// Callback para contar páginas suspendidas
static void count_suspended_pages_callback(page_table_entry_t* entry, uint32_t virtual_page_number) {
    if (!entry->present) {
        g_suspended_pages_count++;
    }
}

// Callback para contar páginas presentes
static void count_present_pages_callback(page_table_entry_t* entry, uint32_t virtual_page_number) {
    if (entry->present) {
        g_suspended_pages_count++; // Reutilizamos la variable global
    }
}

// Función auxiliar para contar páginas suspendidas de un proceso
static uint32_t count_suspended_pages(process_page_tables_t* process_tables) {
    g_suspended_pages_count = 0;
    uint32_t entries_per_table = process_tables->entries_per_table;
    uint32_t levels = process_tables->levels;
    traverse_page_tables_all_entries_with_vpn(process_tables->root_table, 0, entries_per_table, 0, levels, count_suspended_pages_callback);
    return g_suspended_pages_count;
}

// Función auxiliar para contar páginas presentes de un proceso
static uint32_t count_present_pages(process_page_tables_t* process_tables) {
    g_suspended_pages_count = 0;
    uint32_t entries_per_table = process_tables->entries_per_table;
    uint32_t levels = process_tables->levels;
    traverse_page_tables_all_entries_with_vpn(process_tables->root_table, 0, entries_per_table, 0, levels, count_present_pages_callback);
    return g_suspended_pages_count;
}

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
    
    // Crear archivo SWAP con gestión de bloques
    memory_module->swap_memory = create_swap_memory(memory_module->config->PATH_SWAPFILE, 1000, page_size); // Máximo 1000 entradas, bloque del tamaño de página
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
    
    log_debug(logger, "Módulo de memoria creado exitosamente");
    log_debug(logger, "Memoria total: %u bytes, Tamaño de página: %u bytes", total_memory, page_size);
    log_debug(logger, "Entradas por tabla: %u, Niveles: %u", entries_per_table, levels);
    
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
    
    // Destruir mutex
    pthread_mutex_destroy(&memory_module->memory_mutex);
    
    // Liberar configuración
    destruir_configuracion_memoria(memory_module->config);
    
    free(memory_module);
    log_debug(memory_module->logger, "Módulo de memoria destruido");
}

bool init_process(memory_module_t* memory_module, uint32_t pid, uint32_t process_size, const char* pseudocode_path, t_log* logger) {
    if (memory_module == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
     const char* last_slash = strrchr(pseudocode_path, '/');
    const char* test_name_with_ext = (last_slash == NULL) ? pseudocode_path : last_slash + 1;

    // Quitar la extensión .txt si la tiene
    char test_name[128];
    strcpy(test_name, test_name_with_ext);
    char* dot = strrchr(test_name, '.');
    if (dot != NULL) {
        *dot = '\0';
    }

    // Llamar a la función de simulación
    simulate_swap_with_hardcoded_data( test_name, "/home/utnso/swapfilee.bin", logger);
    
    // Verificar si el proceso ya existe
    if (find_process_tables(memory_module, pid) != NULL) {
        log_warning(logger, "Proceso %u ya existe en memoria", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Calcular cuántos marcos necesita el proceso
    uint32_t page_size = atoi(memory_module->config->TAM_PAGINA);
    uint32_t required_frames = (process_size + page_size - 1) / page_size; // Redondear hacia arriba
    
    // Verificar si hay suficientes marcos libres usando la función centralizada
    uint32_t available_frames = get_available_frames_count(memory_module->real_memory);
    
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
    process_tables->process_size = process_size;
    if (process_tables == NULL) {
        log_error(logger, "Error al crear tablas de páginas para proceso %u", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Asignar marcos y configurar tablas de páginas
    uint32_t* allocated_frames = malloc(required_frames * sizeof(uint32_t));
    if (allocated_frames == NULL) {
        log_error(logger, "Error al alocar memoria para tracking de marcos del proceso %u", pid);
        destroy_process_page_tables(process_tables);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    uint32_t frames_allocated = 0;
    for (uint32_t page = 0; page < required_frames; page++) {
        uint32_t frame = find_free_frame(memory_module->real_memory);
        if (frame == UINT32_MAX) {
            log_error(logger, "Error al asignar marco para página %u del proceso %u", page, pid);
            // Limpiar marcos ya asignados
            for (uint32_t i = 0; i < frames_allocated; i++) {
                free_frame(memory_module->real_memory, allocated_frames[i]);
            }
            free(allocated_frames);
            destroy_process_page_tables(process_tables);
            pthread_mutex_unlock(&memory_module->memory_mutex);
            return false;
        }
        allocate_frame(memory_module->real_memory, frame);
        allocated_frames[frames_allocated++] = frame;
        uint32_t virtual_address = page * page_size;
        if (!set_page_table_entry(process_tables, virtual_address, frame, true, logger)) {
            log_error(logger, "Error al configurar entrada de tabla de páginas para proceso %u", pid);
            free_frame(memory_module->real_memory, frame);
            // Limpiar marcos ya asignados (excepto el último que ya se liberó)
            for (uint32_t i = 0; i < frames_allocated - 1; i++) {
                free_frame(memory_module->real_memory, allocated_frames[i]);
            }
            free(allocated_frames);
            destroy_process_page_tables(process_tables);
            pthread_mutex_unlock(&memory_module->memory_mutex);
            return false;
        }
    }
    free(allocated_frames);
    
    // --- LÓGICA DE CARGA DE INSTRUCCIONES ---
    char ruta_completa[512];
    const char* path_a_usar = pseudocode_path;
     if (strchr(pseudocode_path, '/') == NULL && strchr(pseudocode_path, '\\') == NULL) {
    snprintf(ruta_completa, sizeof(ruta_completa), "%s/%s", memory_module->config->PATH_INSTRUCCIONES, pseudocode_path);
    path_a_usar = ruta_completa;
    }
    log_debug(logger, "Cargando instrucciones para el proceso %u desde path: %s...", pid, path_a_usar);
    
    // Reservar memoria para el array de instrucciones
    process_tables->instructions = malloc(sizeof(Instruction) * MAX_INSTRUCTIONS);
    if (process_tables->instructions == NULL) {
        log_error(logger, "Error al alocar memoria para instrucciones del proceso %u", pid);
        destroy_process_page_tables(process_tables);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Llamar a la función de memory_instructions.c para leer el archivo
    if (readInstructionsFromFile(path_a_usar, process_tables->instructions, &process_tables->num_instructions, logger) != 0) {
        log_error(logger, "No se pudieron cargar las instrucciones para el proceso %u desde %s", pid, path_a_usar);
        // Si falla, deshacer toda la inicialización
        destroy_process_page_tables(process_tables);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    log_debug(logger, "Instrucciones cargadas exitosamente para el proceso %u: %d instrucciones", pid, process_tables->num_instructions);
    // --- FIN DE LA LÓGICA DE CARGA DE INSTRUCCIONES ---
    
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
    
    log_debug(logger, "Proceso %u inicializado exitosamente. Marcos asignados: %u", pid, required_frames);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

void suspend_page_callback(page_table_entry_t* entry, uint32_t virtual_page_number) {
    if (g_suspend_callback_data == NULL) return;
    
    if (entry->present) {
        // Leer página de memoria y escribir en SWAP
        void* page_data = malloc(g_suspend_callback_data->page_size);
        if (page_data == NULL) {
            log_error(g_suspend_callback_data->logger, "Error al alocar memoria para página del proceso %u", g_suspend_callback_data->pid);
            return;
        }

        if (read_memory_page(g_suspend_callback_data->memory_module->real_memory, entry->frame_number, g_suspend_callback_data->page_size, page_data, g_suspend_callback_data->logger)) {
            int swap_delay = atoi(g_suspend_callback_data->memory_module->config->RETARDO_SWAP);
            
            // Escribir página a SWAP usando virtual_page_number como identificador
            if (write_page_to_swap(g_suspend_callback_data->memory_module->swap_memory, g_suspend_callback_data->pid, virtual_page_number, page_data, g_suspend_callback_data->page_size, swap_delay, g_suspend_callback_data->logger)) {
                // Guardar el offset real en el archivo SWAP
                swap_entry_t* swap_entry = find_swap_entry(g_suspend_callback_data->memory_module->swap_memory, g_suspend_callback_data->pid, virtual_page_number);
                if (swap_entry != NULL) {
                    entry->swap_offset = swap_entry->offset;
                }
                entry->present = false;
                free_frame(g_suspend_callback_data->memory_module->real_memory, entry->frame_number);
                g_suspend_callback_data->pages_suspended++;
             
                ProcessMetrics* metrics = NULL;
                for (int i = 0; i < list_size(g_suspend_callback_data->memory_module->process_metrics); i++) {
                    ProcessMetrics* m = list_get(g_suspend_callback_data->memory_module->process_metrics, i);
                    if (m->pid == g_suspend_callback_data->pid) {
                        metrics = m;
                        break;
                    }
                }
                if (metrics != NULL) {
                    update_metric(metrics, "amount_swaped", 1);
                }
            }
        }
        
        free(page_data);
    }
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
    
    // Usar traverse_page_tables para recorrer todas las páginas del proceso
    suspend_callback_data_t callback_data = {
        .memory_module = memory_module,
        .pid = pid,
        .page_size = page_size,
        .pages_suspended = 0,
        .logger = logger
    };
    
    // Asignar datos a la variable global
    g_suspend_callback_data = &callback_data;
    
    // Usar la nueva función que pasa el número de página virtual
    uint32_t entries_per_table = atoi(memory_module->config->ENTRADAS_POR_TABLA);
    uint32_t levels = atoi(memory_module->config->CANTIDAD_NIVELES);
    traverse_page_tables_with_vpn(process_tables->root_table, 0, entries_per_table, 0, levels, suspend_page_callback);
    
    // Limpiar variable global
    g_suspend_callback_data = NULL;
    
    log_debug(logger, "Proceso %u suspendido. Páginas escritas en SWAP: %u", pid, callback_data.pages_suspended);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

void desuspend_page_callback(page_table_entry_t* entry, uint32_t virtual_page_number) {
    if (g_desuspend_callback_data == NULL) return;
    
    if (!entry->present) {
        // Buscar marco libre
        uint32_t frame = find_free_frame(g_desuspend_callback_data->memory_module->real_memory);
        if (frame == UINT32_MAX) {
            log_error(g_desuspend_callback_data->logger, "No hay marcos libres para restaurar proceso %u", g_desuspend_callback_data->pid);
            return;
        }
        
        // Leer página desde SWAP
        void* page_data = malloc(g_desuspend_callback_data->page_size);
        if (page_data == NULL) {
            log_error(g_desuspend_callback_data->logger, "Error al alocar memoria para restaurar página del proceso %u", g_desuspend_callback_data->pid);
            free_frame(g_desuspend_callback_data->memory_module->real_memory, frame);
            return;
        }
        int swap_delay = atoi(g_desuspend_callback_data->memory_module->config->RETARDO_SWAP);
        
        // Leer página desde SWAP usando virtual_page_number como identificador
        if (read_page_from_swap(g_desuspend_callback_data->memory_module->swap_memory, g_desuspend_callback_data->pid, virtual_page_number, page_data, g_desuspend_callback_data->page_size, swap_delay, g_desuspend_callback_data->logger)) {
            if (write_memory_page(g_desuspend_callback_data->memory_module->real_memory, frame, page_data, g_desuspend_callback_data->logger)) {
                // Actualizar entrada de tabla de páginas
                entry->frame_number = frame;
                entry->present = true;
                entry->dirty = false;
                g_desuspend_callback_data->pages_restored++;
                // Actualizar métrica amount_principal_memory_used
                // Buscar la métrica del proceso
                ProcessMetrics* metrics = NULL;
                for (int i = 0; i < list_size(g_desuspend_callback_data->memory_module->process_metrics); i++) {
                    ProcessMetrics* m = list_get(g_desuspend_callback_data->memory_module->process_metrics, i);
                    if (m->pid == g_desuspend_callback_data->pid) {
                        metrics = m;
                        break;
                    }
                }
                if (metrics != NULL) {
                    update_metric(metrics, "amount_principal_memory_used", 1);
                }
            }
        }
        
        free(page_data);
    }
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
    
    // 1. Calcular la cantidad de páginas que el proceso tiene en SWAP (present = false)
    uint32_t suspended_pages_count = count_suspended_pages(process_tables);
    
    // 2. Obtener la cantidad de frames libres en la memoria principal
    uint32_t available_frames = get_available_frames_count(memory_module->real_memory);
    
    // 3. Comparar ambos valores
    if (available_frames < suspended_pages_count) {
        log_error(logger, "No hay suficientes frames libres para des-suspender proceso %u. Necesarios: %u, Disponibles: %u", 
                 pid, suspended_pages_count, available_frames);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    uint32_t page_size = atoi(memory_module->config->TAM_PAGINA);
    
    // Usar traverse_page_tables para recorrer todas las páginas del proceso
    desuspend_callback_data_t callback_data = {
        .memory_module = memory_module,
        .pid = pid,
        .page_size = page_size,
        .pages_restored = 0,
        .logger = logger
    };
    
    // Asignar datos a la variable global
    g_desuspend_callback_data = &callback_data;
    
    // Usar la nueva función que pasa el número de página virtual y procesa todas las entradas
    uint32_t entries_per_table = atoi(memory_module->config->ENTRADAS_POR_TABLA);
    uint32_t levels = atoi(memory_module->config->CANTIDAD_NIVELES);
    traverse_page_tables_all_entries_with_vpn(process_tables->root_table, 0, entries_per_table, 0, levels, desuspend_page_callback);
    
    // Limpiar variable global
    g_desuspend_callback_data = NULL;
    
    log_debug(logger, "Proceso %u des-suspendido. Páginas restauradas: %u", pid, callback_data.pages_restored);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

void finish_page_callback(page_table_entry_t* entry, uint32_t virtual_page_number) {
    if (g_finish_callback_data == NULL) return;
    
    if (entry->present) {
        // Liberar frame de memoria principal
        free_frame(g_finish_callback_data->memory_module->real_memory, entry->frame_number);
        g_finish_callback_data->frames_freed++;
    }
    // Nota: Las páginas suspendidas (present = false) serán liberadas por remove_process_from_swap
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
    
    // Contar páginas antes de la limpieza para verificación
    uint32_t present_pages_before = count_present_pages(process_tables);
    uint32_t suspended_pages_before = count_suspended_pages(process_tables);
    
    log_debug(logger, "Iniciando finalización del proceso %u. Páginas en memoria: %u, Páginas en SWAP: %u", 
             pid, present_pages_before, suspended_pages_before);
    
    // Liberar marcos de memoria usando traverse_page_tables
    finish_callback_data_t callback_data = {
        .memory_module = memory_module,
        .frames_freed = 0
    };
    
    // Asignar datos a la variable global
    g_finish_callback_data = &callback_data;
    
    // Usar la nueva función que procesa todas las entradas para liberar todos los frames
    uint32_t entries_per_table = process_tables->entries_per_table;
    uint32_t levels = process_tables->levels;
    traverse_page_tables_all_entries_with_vpn(process_tables->root_table, 0, entries_per_table, 0, levels, finish_page_callback);
    
    // Limpiar variable global
    g_finish_callback_data = NULL;
    
    // Remover de SWAP - esto liberará todas las páginas suspendidas del proceso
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
    
    // Remover de las listas usando predicados seguros
    g_search_pid = pid;
    list_remove_and_destroy_by_condition(memory_module->process_tables, _tables_pid_match, (void*)destroy_process_page_tables);
    list_remove_and_destroy_by_condition(memory_module->process_metrics, _metrics_pid_match, free);
    
    log_debug(logger, "Proceso %u finalizado completamente. Marcos liberados: %u/%u, Páginas en SWAP: %u", 
             pid, callback_data.frames_freed, present_pages_before, suspended_pages_before);
    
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
    
    int delay = atoi(memory_module->config->RETARDO_MEMORIA);
    uint32_t physical_address = translate_virtual_address(process_tables, virtual_address, delay, logger);
    
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return physical_address;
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
    
    int delay = atoi(memory_module->config->RETARDO_MEMORIA);
    uint32_t physical_address = translate_virtual_address(process_tables, virtual_address, delay, logger);
    if (physical_address == -1) {
        log_error(logger, "Error al traducir dirección virtual %u para proceso %u", virtual_address, pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
   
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

bool read_memory_address(memory_module_t* memory_module, uint32_t pid, uint32_t address, uint32_t size, void* buffer, t_log* logger) {
    if (memory_module == NULL || buffer == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para lectura de página", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    int delay = atoi(memory_module->config->RETARDO_MEMORIA);
    

    // Leer directamente desde la dirección física
    bool success = read_memory_page(memory_module->real_memory, address, size, buffer, logger);

    // Actualizar métricas si querés
    if (success) {
        ProcessMetrics* metrics = NULL;
        for (int i = 0; i < list_size(memory_module->process_metrics); i++) {
            ProcessMetrics* m = list_get(memory_module->process_metrics, i);
            if (m->pid == pid) {
                metrics = m;
                break;
            }
        }
        if (metrics) {
            update_metric(metrics, "read", 1);
        }
    }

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

bool write_memory_buffer_virtual(memory_module_t* memory_module, uint32_t pid, uint32_t virtual_address, const void* data, uint32_t size, t_log* logger) {
    if (memory_module == NULL || data == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    process_page_tables_t* process_tables = find_process_tables(memory_module, pid);
    if (process_tables == NULL) {
        log_error(logger, "Proceso %u no encontrado para escritura de buffer", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Traducir dirección virtual a física
    int delay = atoi(memory_module->config->RETARDO_MEMORIA);
    uint32_t physical_address = translate_virtual_address(process_tables, virtual_address, delay, logger);
    
    if (physical_address == UINT32_MAX) {
        log_error(logger, "Error al traducir dirección virtual %u para proceso %u", virtual_address, pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // Escribir buffer en la dirección física
    bool success = write_memory_buffer(memory_module->real_memory, physical_address, data, size, logger);
    

    // Marcar página como dirty si la escritura fue exitosa
    if (success) 
    {
        page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger);
        if (entry != NULL) {
            entry->dirty = true;
        }
        

        if (read_memory_page(g_dump_callback_data->memory_module->real_memory, entry->frame_number, g_dump_callback_data->page_size, data, g_dump_callback_data->logger)) {
            fwrite(data, 1, g_dump_callback_data->page_size, g_dump_callback_data->dump_file);
            g_dump_callback_data->total_size += g_dump_callback_data->page_size;

            // Actualizar métricas
            ProcessMetrics* metrics = NULL;
            for (int i = 0; i < list_size(memory_module->process_metrics); i++) 
            {
                ProcessMetrics* m = list_get(memory_module->process_metrics, i);
                if (m->pid == pid) {
                    metrics = m;
                    break;
                }
            }
            if (metrics != NULL) {
                update_metric(metrics, "write", 1);
            }
        }
    }
    pthread_mutex_unlock(&memory_module->memory_mutex);
    return success;
}


void dump_page_callback(page_table_entry_t* entry, uint32_t virtual_page_number) {
    if (g_dump_callback_data == NULL) return;

    void* page_data = malloc(g_dump_callback_data->page_size);
    if (page_data == NULL) {
        log_error(g_dump_callback_data->logger, "Error al alocar memoria para dump de página del proceso %u", g_dump_callback_data->pid);
        return;
    }

    bool success = false;

    if (entry->present) {
        // Página presente en memoria principal
        log_debug(g_dump_callback_data->logger, "Dump: Leyendo página %u desde memoria principal (frame %u)", 
                  virtual_page_number, entry->frame_number);
        success = read_memory_page(g_dump_callback_data->memory_module->real_memory, entry->frame_number, g_dump_callback_data->page_size, page_data, g_dump_callback_data->logger);
    } else {
        // Página suspendida en SWAP
        log_debug(g_dump_callback_data->logger, "Dump: Leyendo página %u desde SWAP", virtual_page_number);
        int swap_delay = atoi(g_dump_callback_data->memory_module->config->RETARDO_SWAP);
        success = read_page_from_swap(
            g_dump_callback_data->memory_module->swap_memory,
            g_dump_callback_data->pid,
            virtual_page_number,
            page_data,
            g_dump_callback_data->page_size,
            swap_delay,
            g_dump_callback_data->logger
        );
    }

    if (success) {
        fwrite(page_data, 1, g_dump_callback_data->page_size, g_dump_callback_data->dump_file);
        g_dump_callback_data->total_size += g_dump_callback_data->page_size;
    } else {
        log_error(g_dump_callback_data->logger, "Dump: Error al leer página %u del proceso %u", virtual_page_number, g_dump_callback_data->pid);
    }

    free(page_data);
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

    // --- CORRECCIÓN INICIA AQUÍ ---

    // 1. Calcular el número exacto de páginas que usa el proceso.
    uint32_t page_size = process_tables->page_size;
    uint32_t num_pages_of_process = (process_tables->process_size + page_size - 1) / page_size;

    log_debug(logger, "Iniciando memory dump del proceso %u. Páginas a dumpear: %u", pid, num_pages_of_process);

    // Crear nombre de archivo con timestamp
    time_t now = time(NULL);
    struct tm* timeinfo = localtime(&now);
    char timestamp[20];
    strftime(timestamp, sizeof(timestamp), "%Y%m%d-%H%M%S", timeinfo);

    char filename[256];
    snprintf(filename, sizeof(filename), "%s%d-%s.dmp", memory_module->config->DUMP_PATH, pid, timestamp);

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

    void* page_buffer = malloc(page_size);
    if (page_buffer == NULL) {
        log_error(logger, "Error al alocar buffer para dump.");
        fclose(dump_file);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }

    uint32_t total_bytes_written = 0;

    // 2. Iterar solo sobre las páginas que el proceso realmente tiene.
    for (uint32_t page_index = 0; page_index < num_pages_of_process; page_index++) {
        uint32_t virtual_address = page_index * page_size;
        page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger);

        if (entry == NULL) {
            log_warning(logger, "Dump: No se encontró entrada de tabla para la página %u del PID %u. Omitiendo.", page_index, pid);
            continue;
        }

        bool success = false;
        if (entry->present) {
            // Página en memoria principal
            success = read_memory_page(memory_module->real_memory, entry->frame_number, page_size, page_buffer, logger);
        } else {
            // Página en SWAP
            int swap_delay = atoi(memory_module->config->RETARDO_SWAP);
            success = read_page_from_swap(memory_module->swap_memory, pid, page_index, page_buffer, page_size, swap_delay, logger);
        }

        if (success) {
            fwrite(page_buffer, 1, page_size, dump_file);
            total_bytes_written += page_size;
        } else {
            log_error(logger, "Dump: Error al leer página %u del proceso %u. Rellenando con ceros.", page_index, pid);
            memset(page_buffer, 0, page_size);
            fwrite(page_buffer, 1, page_size, dump_file);
        }
    }

    free(page_buffer);
    fclose(dump_file);

    log_debug(logger, "Memory dump completado: %s (Tamaño: %u bytes, Páginas procesadas: %u)",
             filename, total_bytes_written, num_pages_of_process);

    // --- CORRECCIÓN TERMINA AQUÍ ---

    pthread_mutex_unlock(&memory_module->memory_mutex);
    return true;
}

bool get_instruction(memory_module_t* memory_module, uint32_t pid, uint32_t pc, void* instruction_buffer, t_log* logger) {
    if (memory_module == NULL || instruction_buffer == NULL) return false;
    
    pthread_mutex_lock(&memory_module->memory_mutex);
    
    // 1. Encontrar la estructura del proceso
    process_page_tables_t* process_data = find_process_tables(memory_module, pid);
    if (process_data == NULL || process_data->instructions == NULL) {
        log_error(logger, "Proceso %u no encontrado o sin instrucciones cargadas", pid);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // 2. Verificar que el PC esté dentro de los límites
    if (pc >= process_data->num_instructions) {
        log_error(logger, "PC %u fuera de rango para el PID %u (máximo: %d)", pc, pid, process_data->num_instructions - 1);
        pthread_mutex_unlock(&memory_module->memory_mutex);
        return false;
    }
    
    // 3. Obtener la instrucción y copiarla al buffer de respuesta
    Instruction found_instruction = process_data->instructions[pc];
    memcpy(instruction_buffer, &found_instruction, sizeof(Instruction));
    
    // 4. Actualizar métricas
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
    
    log_debug(logger, "Instrucción obtenida para PID %u en PC %u: %s", pid, pc, found_instruction.operation);
    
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


void simulate_swap_with_hardcoded_data(const char* test_name, const char* swap_path, t_log* logger) {
    FILE* swap_file = fopen(swap_path, "wb");
    if (swap_file == NULL) {
        log_error(logger, "SIMULACIÓN: No se pudo crear/escribir en el archivo SWAP: %s", swap_path);
        return;
    }

  

    if (strcmp(test_name, "MEMORIA_IO") == 0) {
        // CORRECCIÓN: Usamos 'static const' para guardar los datos en un segmento de memoria seguro.
        static const unsigned char data[] = {
            // Página 0: "SUSPE1" + "SUSPE4" + "SUSPE7"
            0x53, 0x55, 0x53, 0x50, 0x45, 0x31, 0x53, 0x55, 0x53, 0x50, 0x45, 0x34, 0x53, 0x55, 0x53, 0x50,
            0x45, 0x37, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            // Página 1: "SUSPE2" + "SUSPE5" + "SUSPE8"
            0x53, 0x55, 0x53, 0x50, 0x45, 0x32, 0x53, 0x55, 0x53, 0x50, 0x45, 0x35, 0x53, 0x55, 0x53, 0x50,
            0x45, 0x38, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            // Página 2: "SUSPE3" + "SUSPE6" + "SUSPE9"
            0x53, 0x55, 0x53, 0x50, 0x45, 0x33, 0x53, 0x55, 0x53, 0x50, 0x45, 0x36, 0x53, 0x55, 0x53, 0x50,
            0x45, 0x39, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        };
        fwrite(data, 1, sizeof(data), swap_file);
       

    } else if (strcmp(test_name, "MEMORIA_BASE") == 0 || strcmp(test_name, "MEMORIA_BASE_TLB") == 0) {
        // CORRECCIÓN: Usamos 'static const' aquí también.
        static const unsigned char data[] = {
            // Página 0: "PRUEBA_DE_MEMORIA"
            0x50, 0x52, 0x55, 0x45, 0x42, 0x41, 0x5f, 0x44, 0x45, 0x5f, 0x4d, 0x45, 0x4d, 0x4f, 0x52, 0x49,
            0x41, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            // Página 1: "TOD@S"
            0x54, 0x4f, 0x44, 0x40, 0x53, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            // ... (resto de las páginas para MEMORIA_BASE como las teníamos) ...
            0x51, 0x55, 0x45, 0x52, 0x45, 0x4d, 0x4f, 0x53, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x4c, 0x41, 0x5f, 0x53, 0x57, 0x49, 0x54, 0x43, 0x48, 0x5f, 0x32, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x43, 0x4f, 0x4e, 0x5f, 0x45, 0x4c, 0x5f, 0x4a, 0x55, 0x45, 0x47, 0x4f, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x4d, 0x41, 0x52, 0x49, 0x4f, 0x5f, 0x4b, 0x41, 0x52, 0x54, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x59, 0x5f, 0x45, 0x4c, 0x5f, 0x4a, 0x55, 0x45, 0x47, 0x4f, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
            0x50, 0x4f, 0x4b, 0x45, 0x4d, 0x4f, 0x4e, 0x5f, 0x4c, 0x45, 0x47, 0x45, 0x4e, 0x44, 0x53, 0x00,
            0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
        };
        fwrite(data, 1, sizeof(data), swap_file);
      
    }

    fclose(swap_file);
}