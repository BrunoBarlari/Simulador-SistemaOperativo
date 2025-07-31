#include "Include/Instrucitions_process/tlb_module.h"

static tlb_entry_t* tlb_head = NULL;
static int tlb_size = 0;
static int tlb_max_entries = 0;
static tlb_algorithm_t algorithm = -1;
static uint64_t global_time = 0;

// Inicializar la TLB con un tamaño máximo y un algoritmo de reemplazo
void tlb_init(int max_entries, tlb_algorithm_t alg) {
    tlb_max_entries = max_entries;
    algorithm = alg;
    tlb_size = 0;
    global_time = 0;
    // Liberar lista previa si existe
    tlb_entry_t* current = tlb_head;
    while (current) {
        tlb_entry_t* temp = current;
        current = current->next;
        free(temp);
    }
    tlb_head = NULL;
}

// Buscar una página en la TLB (lista enlazada)
int tlb_search(int pid, uint32_t page, t_log* logger) {
    global_time++;
    tlb_entry_t* current = tlb_head;
    while (current) {
        if (current->valid && current->pid == pid && current->page == page) {
            if (algorithm == LRU)
                current->last_used = global_time;
            return current->frame;
        }
        current = current->next;
    }
    return -1;
}

// Agregar o reemplazar una entrada en la TLB (lista enlazada)
void tlb_add(int pid, uint32_t page, int frame) {
    global_time++;
    // Si hay espacio, agregar al principio
    if (tlb_size < tlb_max_entries) {
        tlb_entry_t* entry = malloc(sizeof(tlb_entry_t));
        entry->pid = pid;
        entry->page = page;
        entry->frame = frame;
        entry->valid = true;
        entry->insert_time = global_time;
        entry->last_used = global_time;
        entry->next = tlb_head;
        tlb_head = entry;
        tlb_size++;
        return;
    }
    // Si está llena, buscar víctima y reemplazar
    tlb_entry_t *victim = tlb_head, *previous = NULL, *victim_previous = NULL;
    uint64_t min_time = (algorithm == FIFO) ? tlb_head->insert_time : tlb_head->last_used;
    tlb_entry_t* current = tlb_head;
    while (current) {
        uint64_t time = (algorithm == FIFO) ? current->insert_time : current->last_used;
        if (time < min_time) {
            min_time = time;
            victim = current;
            victim_previous = previous;
        }
        previous = current;
        current = current->next;
    }
    // Reemplazar víctima
    victim->pid = pid;
    victim->page = page;
    victim->frame = frame;
    victim->valid = true;
    victim->insert_time = global_time;
    victim->last_used = global_time;
}

// Limpiar entradas de un PID específico
void tlb_clear_pid(int pid) {
    tlb_entry_t* current = tlb_head;
    while (current) {
        if (current->valid && current->pid == pid)
            current->valid = false;
        current = current->next;
    }
}

// Limpiar todas las entradas de la TLB
void tlb_clear_all(void) {
    tlb_entry_t* current = tlb_head;
    while (current) {
        current->valid = false;
        current = current->next;
    }
    tlb_size = 0;
}

// Verificar si la TLB está habilitada
bool tlb_is_enabled(void) {
    return tlb_max_entries > 0;
}