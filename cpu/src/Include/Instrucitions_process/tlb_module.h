#ifndef TLB_H
#define TLB_H

#include "Include/cpu_main.h"

typedef enum { FIFO, LRU } tlb_algoritmo_t;

typedef struct {
    int pid;
    uint32_t pagina;
    int marco;
    uint64_t last_used;    // Para LRU
    uint64_t insert_time;  // Para FIFO
    bool valido;
} entrada_tlb;



#endif