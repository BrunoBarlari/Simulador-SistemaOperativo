#ifndef TLB_H
#define TLB_H

#include "Include/cpu_main.h"

typedef enum {
    FIFO,
    LRU
} tlb_algoritmo_t;

// typedef struct {
//     int pid;
//     uint32_t pagina;
//     int marco;
//     int valido;
//     uint64_t insert_time;
//     uint64_t last_used;
// } entrada_tlb;
// Estructura para la entrada de la TLB como lista

typedef struct tlb_entry {
    int pid;
    uint32_t pagina;
    int marco;
    bool valido;
    uint64_t insert_time;
    uint64_t last_used;
    struct tlb_entry* next;
} tlb_entry_t;

// Inicialización de TLB
void tlb_init(int max_entries, tlb_algoritmo_t algoritmo);

// Operaciones principales
int tlb_buscar(int pid, uint32_t pagina, t_log* logger);
void tlb_agregar(int pid, uint32_t pagina, int marco);

// Limpieza
void tlb_limpiar_pid(int pid);
void tlb_limpiar_todo(void);

bool tlb_enabled(void);

#endif