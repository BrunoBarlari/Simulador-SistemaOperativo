#ifndef CACHE_MODULE_H
#define CACHE_MODULE_H

#include "Include/cpu_main.h"

// Estructura de una entrada de caché de páginas
typedef struct {
    int pid;
    uint32_t pagina;
    void* contenido;           // Puntero a los datos de la página
    bool modificado;           // Bit de modificado (dirty)
    bool uso;                  // Bit de uso (para CLOCK/CLOCK-M)
} cache_entry_t;

// Variables globales de la caché
static cache_entry_t* cache = NULL;
static int cache_max_entries = 0; //
static int cache_delay = 0; //
static int cache_page_size = 0;
static int clock_pointer = 0;
static bool cache_enabled = false; //
static enum { CLOCK, CLOCK_M} cache_algoritmo = CLOCK;//

// Inicializa la caché de páginas
void cache_init(int max_entries, int page_size, const char* algoritmo);

// Busca una página en la caché, devuelve puntero a la entrada o NULL
void* cache_leer(int pid, uint32_t pagina);

// Escribe datos en una página de la caché
void cache_escribir(int pid, uint32_t pagina, void* datos);

// Carga una página en la caché (con posible reemplazo)
void cache_cargar(int pid, uint32_t pagina, void* contenido, bool modificado);

// Marca una página como modificada
void cache_marcar_modificada(int pid, uint32_t pagina);

// Desaloja todas las páginas de un proceso (escribe las modificadas en memoria)
void cache_desalojar_proceso(int pid);

// Limpia toda la caché
void cache_limpiar(void);

#endif // CACHE_MODULE_H