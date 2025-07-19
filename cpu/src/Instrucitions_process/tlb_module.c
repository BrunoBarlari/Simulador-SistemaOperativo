#include "Include/Instrucitions_process/tlb_module.h"

static tlb_entry_t* tlb_head = NULL;
static int tlb_size = 0;
static int tlb_max_entries = 0;
static tlb_algoritmo_t algoritmo = -1;
static uint64_t global_time = 0;

void tlb_init(int max_entries, tlb_algoritmo_t alg) {
    tlb_max_entries = max_entries;
    algoritmo = alg;
    tlb_size = 0;
    global_time = 0;
    // Liberar lista previa si existe
    tlb_entry_t* curr = tlb_head;
    while (curr) {
        tlb_entry_t* tmp = curr;
        curr = curr->next;
        free(tmp);
    }
    tlb_head = NULL;
}

// Buscar una página en la TLB (lista)
int tlb_buscar(int pid, uint32_t pagina, t_log* logger) {
    global_time++;
    tlb_entry_t* curr = tlb_head;
    while (curr) {
        if (curr->valido && curr->pid == pid && curr->pagina == pagina) {
            if (algoritmo == LRU)
                curr->last_used = global_time;
            return curr->marco;
        }
        curr = curr->next;
    }
    return -1;
}

// Agregar o reemplazar entrada en la TLB (lista)
void tlb_agregar(int pid, uint32_t pagina, int marco) {
    global_time++;
    // Si hay lugar, agrego al principio
    if (tlb_size < tlb_max_entries) {
        tlb_entry_t* entry = malloc(sizeof(tlb_entry_t));
        entry->pid = pid;
        entry->pagina = pagina;
        entry->marco = marco;
        entry->valido = true;
        entry->insert_time = global_time;
        entry->last_used = global_time;
        entry->next = tlb_head;
        tlb_head = entry;
        tlb_size++;
        return;
    }
    // Si está llena, buscar víctima y reemplazar
    tlb_entry_t *victima = tlb_head, *prev = NULL, *victima_prev = NULL;
    uint64_t min_time = (algoritmo == FIFO) ? tlb_head->insert_time : tlb_head->last_used;
    tlb_entry_t* curr = tlb_head;
    while (curr) {
        uint64_t time = (algoritmo == FIFO) ? curr->insert_time : curr->last_used;
        if (time < min_time) {
            min_time = time;
            victima = curr;
            victima_prev = prev;
        }
        prev = curr;
        curr = curr->next;
    }
    // Reemplazar víctima
    victima->pid = pid;
    victima->pagina = pagina;
    victima->marco = marco;
    victima->valido = true;
    victima->insert_time = global_time;
    victima->last_used = global_time;
}

// Limpiar entradas de un PID
void tlb_limpiar_pid(int pid) {
    tlb_entry_t* curr = tlb_head;
    while (curr) {
        if (curr->valido && curr->pid == pid)
            curr->valido = false;
        curr = curr->next;
    }
}

// Limpiar toda la TLB
void tlb_limpiar_todo(void) {
    tlb_entry_t* curr = tlb_head;
    while (curr) {
        curr->valido = false;
        curr = curr->next;
    }
    tlb_size = 0;
}

// TLB habilitada
bool tlb_enabled(void) {
    return tlb_max_entries > 0;
}




// #include "Include/Instrucitions_process/tlb_module.h"

// static int tlb_size = 0;
// static int tlb_max_entries = 0;
// static tlb_algoritmo_t algoritmo = NULL;
// static uint64_t global_time = 0;

// void tlb_init(int max_entries, tlb_algoritmo_t alg) {
//     tlb_max_entries = max_entries;
//     algoritmo = alg;
//     memset(tlb, 0, sizeof(tlb));
//     tlb_size = 0;
//     global_time = 0;
// }

// int tlb_buscar(int pid, uint32_t pagina, t_log* logger) {
//     global_time++;
//     for (int i = 0; i < tlb_size; i++) {
//         if (tlb[i].valido && tlb[i].pid == pid && tlb[i].pagina == pagina) {
//             if (algoritmo == LRU)
//                 tlb[i].last_used = global_time;
//             return tlb[i].marco;
//         }
//     }
//     return -1;
// }

// void tlb_agregar(int pid, uint32_t pagina, int marco) {
//     global_time++;
//     // Si hay lugar, agrego
//     for (int i = 0; i < tlb_max_entries; i++) {
//         if (!tlb[i].valido) {
//             tlb[i].pid = pid;
//             tlb[i].pagina = pagina;
//             tlb[i].marco = marco;
//             tlb[i].valido = true;
//             tlb[i].insert_time = global_time;
//             tlb[i].last_used = global_time;
//             if (i >= tlb_size) tlb_size = i + 1;
//             return;
//         }
//     }
//     // Si está llena, reemplazo según algoritmo
//     int victima = 0;
//     if (algoritmo == FIFO) {
//         uint64_t min_time = tlb[0].insert_time;
//         for (int i = 1; i < tlb_max_entries; i++)
//             if (tlb[i].insert_time < min_time) { min_time = tlb[i].insert_time; victima = i; }
//     } else { // LRU
//         uint64_t min_time = tlb[0].last_used;
//         for (int i = 1; i < tlb_max_entries; i++)
//             if (tlb[i].last_used < min_time) { min_time = tlb[i].last_used; victima = i; }
//     }
//     tlb[victima].pid = pid;
//     tlb[victima].pagina = pagina;
//     tlb[victima].marco = marco;
//     tlb[victima].valido = true;
//     tlb[victima].insert_time = global_time;
//     tlb[victima].last_used = global_time;
// }

// void tlb_limpiar_pid(int pid) {
//     for (int i = 0; i < tlb_size; i++) {
//         if (tlb[i].valido && tlb[i].pid == pid)
//             tlb[i].valido = false;
//     }
// }

// void tlb_limpiar_todo(void) {
//     for (int i = 0; i < tlb_size; i++)
//         tlb[i].valido = false;
//     tlb_size = 0;
// }

// bool tlb_enabled(void) {
//     return tlb_max_entries == 0;
// }
