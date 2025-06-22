#ifndef TLB_H
#define TLB_H

#include <stdint.h>
#include <stdbool.h>
#include <commons/log.h>

typedef enum { FIFO, LRU } tlb_algoritmo_t;

typedef struct {
    int pid;
    uint32_t pagina;
    int marco;
    uint64_t last_used;    // Para LRU
    uint64_t insert_time;  // Para FIFO
    bool valido;
} entrada_tlb;

// Inicializa la TLB con cantidad de entradas y algoritmo
void tlb_init(int max_entries, tlb_algoritmo_t alg);

// Busca un marco en la TLB, devuelve -1 si no está
int tlb_buscar(int pid, uint32_t pagina, t_log* logger);

// Agrega una entrada a la TLB (reemplaza si está llena)
void tlb_agregar(int pid, uint32_t pagina, int marco);

// Limpia todas las entradas de la TLB para un PID (al desalojar proceso)
void tlb_limpiar_pid(int pid);

// Limpia toda la TLB
void tlb_limpiar_todo(void);

#endif