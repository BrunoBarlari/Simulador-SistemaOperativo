#include "Include/Instrucitions_process/cache_module.h"

// Inicializo funcs privadas
void cache_delay();


// Variables globales de la caché
static cache_entry_t* cache = NULL;
static int cache_max_entries = 0; //
static int cache_delay_time = 0; //
static int cache_page_size = 0;
static int clock_pointer = 0;
static bool cache_enabled = false; //
static enum { CLOCK, CLOCK_M} cache_algoritmo = CLOCK;//


// Inicializar la caché de páginas
void cache_init(int max_entries, int page_size, const char* algoritmo) {
    cache_max_entries = max_entries;
    cache_page_size = page_size;
    cache_enabled = (max_entries > 0);
    cache = cache_enabled ? calloc(max_entries, sizeof(cache_entry_t)) : NULL;
    clock_pointer = 0;
    if (algoritmo && strcmp(algoritmo, "CLOCK-M") == 0)
        cache_algoritmo = CLOCK_M;
    else
        cache_algoritmo = CLOCK;
    if(cache_enabled){
        for (int i = 0; i < max_entries; i++) {
            cache[i].pid = -1; // Inicializar PID como -1 (no asignado)
            cache[i].page = -1; // Inicializar página como -1 (no asignada)
        }
    }
}

// Buscar una página en la caché
cache_entry_t* cache_find_page(int pid, uint32_t page) {
    // Esperar el retardo de la caché
    cache_delay();
    for (int i = 0; i < cache_max_entries; i++) {
        if (cache[i].content && cache[i].pid == pid && cache[i].page == page) {
            cache[i].use = true;
            return &cache[i];
        }
    }
    return NULL;
}

// Cargar una página en la caché (reemplazo si es necesario)
int cache_load_page(int pid, uint32_t page, void* content, bool modified, t_cycle_process* process_context) {
    // Esperar el retardo de la caché
    cache_delay();
    // Log del contenido
    log_debug(process_context->logger, "PID: %d - Cache Load - Página: %u, Contenido: %s", pid, page, (char*)content);
    // Buscar espacio libre
    for (int i = 0; i < cache_max_entries; i++) {
        if (!cache[i].content) {
            cache[i].pid = pid;
            cache[i].page = page;
            cache[i].content = malloc(cache_page_size);
            memcpy(cache[i].content, content, cache_page_size);
            cache[i].modified = modified;
            cache[i].use = true;
            // Log obligatorio Página ingresada en Caché: “PID: <PID> - Cache Add - Pagina: <NUMERO_PAGINA>”);
            log_info(process_context->logger, "PID: %d - Cache Add - Página: %u", pid, page);
            return EXIT_SUCCESS; // Indica que se ha cargado correctamente
        }
    }
    // Si está llena, aplicar reemplazo CLOCK o CLOCK-M
    int cacheVictimIndex = cache_substitution();
    // Si la víctima está modificada, escribir en memoria antes de reemplazar
    if (cache[cacheVictimIndex].modified) {
        if(cache_mem_write(cache[cacheVictimIndex].pid, cache[cacheVictimIndex].page, cache[cacheVictimIndex].content, process_context) == EXIT_FAILURE) {
            return EXIT_FAILURE; // Indica error al escribir en memoria
        }
    }

    free(cache[cacheVictimIndex].content);
    cache[cacheVictimIndex].pid = pid;
    cache[cacheVictimIndex].page = page;
    cache[cacheVictimIndex].content = malloc(cache_page_size);
    memcpy(cache[cacheVictimIndex].content, content, cache_page_size);
    cache[cacheVictimIndex].modified = modified;
    cache[cacheVictimIndex].use = true;
    // Log obligatorio Página ingresada en Caché: “PID: <PID> - Cache Add - Pagina: <NUMERO_PAGINA>”); 
    log_info(process_context->logger, "PID: %d - Cache Add - Página: %u", pid, page);

    return EXIT_SUCCESS;
}

// Algoritmo de reemplazo CLOCK/CLOCK-M // clock 1
int cache_substitution() {
    int i = 0;
    while (i < 2 * cache_max_entries) {
        cache_entry_t* entry = &cache[clock_pointer];
        if (!entry->use) {
            if (cache_algoritmo == CLOCK || !entry->modified) {
                int idx = clock_pointer;
                clock_pointer = (clock_pointer + 1) % cache_max_entries;
                return idx;
            }
        }
        entry->use = false;
        clock_pointer = (clock_pointer + 1) % cache_max_entries;
        i++;
    }
    // Si no se encontró, reemplazar el actual
    int idx = clock_pointer;
    clock_pointer = (clock_pointer + 1) % cache_max_entries;
    return idx;
}

// Marcar una página como modificada en la caché
void cache_mark_modified(int pid, uint32_t page) {
    cache_entry_t* entry = cache_find_page(pid, page);
    if (entry) entry->modified = true;
}

// Leer una página (devuelve puntero a datos en caché o NULL)
void* cache_read(int pid, uint32_t page) {
    // Esperar el retardo de la caché
    cache_delay();    
    cache_entry_t* entry = cache_find_page(pid, page);
    return entry ? entry->content : NULL;
}

// Escribir datos en una página de la caché
void cache_write(int pid, uint32_t pagina, void* datos) {
    // Esperar el retardo de la caché
    cache_delay();    
    cache_entry_t* entry = cache_find_page(pid, pagina);
    if (entry) {
        memcpy(entry->content, datos, cache_page_size);
        entry->modified = true;
    }
}

// Al desalojar un proceso, escribir todas las páginas modificadas en memoria y limpiar la caché
int cache_clear_process(int pid, t_cycle_process* process_context) {
    // Esperar el retardo de la caché
    cache_delay();    
    for (int i = 0; i < cache_max_entries; i++) {
        if (cache[i].content && cache[i].pid == pid) {
            if (cache[i].modified) {
                if(cache_mem_write(cache[i].pid, cache[i].page, cache[i].content, process_context) == EXIT_FAILURE) {
                    log_error(process_context->logger, "Error al escribir página %u del PID %d en memoria", cache[i].page, pid);
                    return EXIT_FAILURE; // Indica error al escribir en memoria
                }
            }
            free(cache[i].content);
            cache[i].content = NULL;
            cache[i].pid = -1; // Limpiar PID
            cache[i].page = -1; // Limpiar página
        }
    }
    return EXIT_SUCCESS; // Indica que se ha limpiado correctamente
}

// Limpiar toda la caché
void cache_clear() {
    for (int i = 0; i < cache_max_entries; i++) {
        if (cache[i].content) {
            free(cache[i].content);
            cache[i].content = NULL;
        }
    }
}

// Escribir una página en memoria principal (debe implementarse según tu protocolo)
int cache_mem_write(int pid, uint32_t pagina, void* content, t_cycle_process* process_context) {
    // Calculo direccion marco
    uint32_t marco = address_traductor(pagina, 0, process_context);
    if (send_write_to_mem(process_context, marco, cache_page_size, content) == EXIT_FAILURE) {
        return EXIT_FAILURE;
    }
    // Log Pagina y contenido enviada
    log_debug(process_context->logger, "PID: %d - Cache send to MEM - Página: %u, Contenido: %s", pid, pagina, (char*)content);
    // Log obligatorio Página Actualizada de Caché a Memoria: “PID: <PID> - Memory Update - Página: <NUMERO_PAGINA> - Frame: <FRAME_EN_MEMORIA_PRINCIPAL>”
    log_info(process_context->logger, "PID: %d - Memory Update - Página: %u - Frame: %u", pid, pagina, marco);
    return EXIT_SUCCESS;
}

bool cache_is_enabled() {
    return cache_enabled;
}

void cache_delay()
{
    if (cache_delay_time > 0) {
        usleep(cache_delay_time*1000); // Convertir a microsegundos
    }
}

// Busca si cache hit
bool cache_hit(int pid, uint32_t page) {
    for (int i = 0; i < cache_max_entries; i++) {
        if (cache[i].pid == pid && cache[i].page == page) {
            return true;
        }
    }
    return false;
}

// Funcion loggear cache
void cache_log() {
    if (!cache_enabled) return;
    printf("Estado de la caché:\n");
    for (int i = 0; i < cache_max_entries; i++) {
        if (cache[i].content) {
            printf("CACHE LOG: Entrada %d: PID: %d, Página: %u, Modificado: %s, Uso: %s\n",
                     i, cache[i].pid, cache[i].page,
                     cache[i].modified ? "Sí" : "No",
                     cache[i].use ? "Sí" : "No");
        }
    }
}