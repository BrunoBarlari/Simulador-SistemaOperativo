#ifndef TLB_MODULE_H
#define TLB_MODULE_H

#include "Include/cpu_main.h"

// Algoritmos de reemplazo de TLB
typedef enum {
    FIFO,
    LRU
} tlb_algorithm_t;

// Estructura para la entrada de la TLB como lista enlazada
typedef struct tlb_entry {
    int pid;                  // Identificador del proceso
    uint32_t page;            // Número de página
    int frame;                // Marco asociado
    bool valid;               // Indica si la entrada es válida
    uint64_t insert_time;     // Tiempo de inserción
    uint64_t last_used;       // Última vez que fue utilizada
    struct tlb_entry* next;   // Puntero al siguiente nodo
} tlb_entry_t;

// Inicialización de TLB
void tlb_init(int max_entries, tlb_algorithm_t algorithm);

// Operaciones principales
int tlb_search(int pid, uint32_t page, t_log* logger);
void tlb_add(int pid, uint32_t page, int frame);

// Limpieza
void tlb_clear_pid(int pid);
void tlb_clear_all(void);

// Verificación de estado
bool tlb_is_enabled(void);

#endif // TLB_MODULE_H