#ifndef CACHE_MODULE_H
#define CACHE_MODULE_H

#include "Include/cpu_main.h"
#include "Include/Communication/CpuMessageSerialization.h"

// Estructura de una entrada de caché de páginas
typedef struct {
    int pid;
    uint32_t page;
    void* content;           // Puntero a los datos de la página
    bool modified;           // Bit de modificado (dirty)
    bool use;                  // Bit de uso (para CLOCK/CLOCK-M)
    uint32_t marco; // Marco asociado (opcional, si se usa en tu implementación)
} cache_entry_t;


// Inicializa la caché de páginas
void cache_init(int max_entries, int page_size, const char* algoritmo);

// Busca una página en la caché, devuelve puntero a la entrada o NULL
int cache_substitution();

// Escribe una página en memoria desde la caché
int cache_mem_write(int pid, uint32_t pagina, void* content);

// Busca una página en la caché, devuelve puntero a la entrada o NULL
void* cache_read(int pid, uint32_t page);

// Escribe datos en una página de la caché
void cache_write(int pid, uint32_t page, void* data);

// Carga una página en la caché (con posible reemplazo)
void cache_load_page(int pid, uint32_t page, void* content, uint32_t marco, bool modified);

// Marca una página como modificada
void cache_mark_modified(int pid, uint32_t page);

// Desaloja todas las páginas de un proceso (escribe las modificadas en memoria)
int cache_clear_process(int pid);

// Limpia toda la caché
void cache_clear(void);

// Verifica si la caché está habilitada
bool cache_is_enabled();

#endif // CACHE_MODULE_H