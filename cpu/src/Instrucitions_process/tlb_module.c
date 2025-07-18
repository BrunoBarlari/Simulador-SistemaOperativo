#include "Include/Instrucitions_process/tlb_module.h"

#define MAX_TLB_ENTRIES 64 // Máximo absoluto, declararla como global y definirla segun config

static entrada_tlb tlb[MAX_TLB_ENTRIES];
static int tlb_size = 0;
static int tlb_max_entries = 0;
static tlb_algoritmo_t algoritmo = FIFO;
static uint64_t global_time = 0;

void tlb_init(int max_entries, tlb_algoritmo_t alg) {
    if (max_entries > MAX_TLB_ENTRIES) max_entries = MAX_TLB_ENTRIES;
    tlb_max_entries = max_entries;
    algoritmo = alg;
    memset(tlb, 0, sizeof(tlb));
    tlb_size = 0;
    global_time = 0;
}

int tlb_buscar(int pid, uint32_t pagina, t_log* logger) {
    if (tlb_max_entries == 0) return -1; // TLB deshabilitada
    global_time++;
    for (int i = 0; i < tlb_size; i++) {
        if (tlb[i].valido && tlb[i].pid == pid && tlb[i].pagina == pagina) {
            if (algoritmo == LRU)
                tlb[i].last_used = global_time;
            return tlb[i].marco;
        }
    }
    return -1;
}

void tlb_agregar(int pid, uint32_t pagina, int marco) {
    if (tlb_max_entries == 0) return; // TLB deshabilitada
    global_time++;
    // Si hay lugar, agrego
    for (int i = 0; i < tlb_max_entries; i++) {
        if (!tlb[i].valido) {
            tlb[i].pid = pid;
            tlb[i].pagina = pagina;
            tlb[i].marco = marco;
            tlb[i].valido = true;
            tlb[i].insert_time = global_time;
            tlb[i].last_used = global_time;
            if (i >= tlb_size) tlb_size = i + 1;
            return;
        }
    }
    // Si está llena, reemplazo según algoritmo
    int victima = 0;
    if (algoritmo == FIFO) {
        uint64_t min_time = tlb[0].insert_time;
        for (int i = 1; i < tlb_max_entries; i++)
            if (tlb[i].insert_time < min_time) { min_time = tlb[i].insert_time; victima = i; }
    } else { // LRU
        uint64_t min_time = tlb[0].last_used;
        for (int i = 1; i < tlb_max_entries; i++)
            if (tlb[i].last_used < min_time) { min_time = tlb[i].last_used; victima = i; }
    }
    tlb[victima].pid = pid;
    tlb[victima].pagina = pagina;
    tlb[victima].marco = marco;
    tlb[victima].valido = true;
    tlb[victima].insert_time = global_time;
    tlb[victima].last_used = global_time;
}

void tlb_limpiar_pid(int pid) {
    for (int i = 0; i < tlb_size; i++) {
        if (tlb[i].valido && tlb[i].pid == pid)
            tlb[i].valido = false;
    }
}

void tlb_limpiar_todo(void) {
    for (int i = 0; i < tlb_size; i++)
        tlb[i].valido = false;
    tlb_size = 0;
}

