#include "Include/Instrucitions_process/cache_module.h"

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
}

// Buscar una página en la caché
cache_entry_t* cache_buscar(int pid, uint32_t pagina) {
    if (!cache_enabled) return NULL;
    for (int i = 0; i < cache_max_entries; i++) {
        if (cache[i].contenido && cache[i].pid == pid && cache[i].pagina == pagina) {
            cache[i].uso = true;
            return &cache[i];
        }
    }
    return NULL;
}

// Cargar una página en la caché (reemplazo si es necesario)
void cache_cargar(int pid, uint32_t pagina, void* contenido, bool modificado) {
    if (!cache_enabled) return;
    // Buscar espacio libre
    for (int i = 0; i < cache_max_entries; i++) {
        if (!cache[i].contenido) {
            cache[i].pid = pid;
            cache[i].pagina = pagina;
            cache[i].contenido = malloc(cache_page_size);
            memcpy(cache[i].contenido, contenido, cache_page_size);
            cache[i].modificado = modificado;
            cache[i].uso = true;
            return;
        }
    }
    // Si está llena, aplicar reemplazo CLOCK o CLOCK-M
    int victima = cache_reemplazo();
    // Si la víctima está modificada, escribir en memoria antes de reemplazar
    if (cache[victima].modificado) {
        cache_escribir_memoria(cache[victima].pid, cache[victima].pagina, cache[victima].contenido);
    }
    free(cache[victima].contenido);
    cache[victima].pid = pid;
    cache[victima].pagina = pagina;
    cache[victima].contenido = malloc(cache_page_size);
    memcpy(cache[victima].contenido, contenido, cache_page_size);
    cache[victima].modificado = modificado;
    cache[victima].uso = true;
}

// Algoritmo de reemplazo CLOCK/CLOCK-M
int cache_reemplazo() {
    int vueltas = 0;
    while (vueltas < 2 * cache_max_entries) {
        cache_entry_t* entry = &cache[clock_pointer];
        if (!entry->uso) {
            if (cache_algoritmo == CLOCK || !entry->modificado) {
                int idx = clock_pointer;
                clock_pointer = (clock_pointer + 1) % cache_max_entries;
                return idx;
            }
        }
        entry->uso = false;
        clock_pointer = (clock_pointer + 1) % cache_max_entries;
        vueltas++;
    }
    // Si no se encontró, reemplazar el actual
    int idx = clock_pointer;
    clock_pointer = (clock_pointer + 1) % cache_max_entries;
    return idx;
}

// Marcar una página como modificada en la caché
void cache_marcar_modificada(int pid, uint32_t pagina) {
    cache_entry_t* entry = cache_buscar(pid, pagina);
    if (entry) entry->modificado = true;
}

// Leer una página (devuelve puntero a datos en caché o NULL)
void* cache_leer(int pid, uint32_t pagina) {
    cache_entry_t* entry = cache_buscar(pid, pagina);
    return entry ? entry->contenido : NULL;
}

// Escribir datos en una página de la caché
void cache_escribir(int pid, uint32_t pagina, void* datos) {
    cache_entry_t* entry = cache_buscar(pid, pagina);
    if (entry) {
        memcpy(entry->contenido, datos, cache_page_size);
        entry->modificado = true;
    }
}

// Al desalojar un proceso, escribir todas las páginas modificadas en memoria y limpiar la caché
void cache_desalojar_proceso(int pid) {
    if (!cache_enabled) return;
    for (int i = 0; i < cache_max_entries; i++) {
        if (cache[i].contenido && cache[i].pid == pid) {
            if (cache[i].modificado) {
                cache_escribir_memoria(cache[i].pid, cache[i].pagina, cache[i].contenido);
            }
            free(cache[i].contenido);
            cache[i].contenido = NULL;
        }
    }
}

// Limpiar toda la caché
void cache_limpiar() {
    if (!cache_enabled) return;
    for (int i = 0; i < cache_max_entries; i++) {
        if (cache[i].contenido) {
            free(cache[i].contenido);
            cache[i].contenido = NULL;
        }
    }
}

// --- Funciones auxiliares a implementar según tu arquitectura ---

// Escribir una página en memoria principal (debe implementarse según tu protocolo)
void cache_escribir_memoria(int pid, uint32_t pagina, void* contenido) {
    // Implementar: enviar WRITE a memoria con dirección física y datos
    // Ejemplo: enviar_write_a_memoria(pid, pagina, contenido);
}
