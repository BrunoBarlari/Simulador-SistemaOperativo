#include "Include/Instrucitions_process/mmu_module.h"
#include "Include/Instrucitions_process/tlb_module.h"
#include "Include/Communication/CpuConnections.h"
#include <math.h>

extern t_mem_params *mem_params;

uint32_t calcular_nro_pagina(uint32_t dir_logica) {
    return dir_logica / mem_params->page_size;
}
uint32_t calcular_desplazamiento(uint32_t dir_logica) {
    return dir_logica % mem_params->page_size;
}
uint32_t calcular_entrada_nivel(uint32_t nro_pagina, uint32_t nivel) {
    return (nro_pagina / (uint32_t)pow(mem_params->entries_per_table, mem_params->levels_of_tables - nivel - 1)) % mem_params->entries_per_table;
}

//extern int pedir_marco_a_memoria(uint32_t pid, uint32_t* entradas, uint32_t niveles, t_log* logger, t_cycle_process* process_context);

uint32_t address_traductor(uint32_t direccion_logica, uint32_t pid, t_log* logger, t_cycle_process* process_context) {
    uint32_t nro_pagina = calcular_nro_pagina(direccion_logica);
    uint32_t desplazamiento = calcular_desplazamiento(direccion_logica);

    int marco = tlb_buscar(pid, nro_pagina, logger);
    if (marco != -1) {
        log_info(logger, "PID: %d - TLB HIT - Página: %u", pid, nro_pagina);
    } else {
        log_info(logger, "PID: %d - TLB MISS - Página: %u", pid, nro_pagina);

        uint32_t* entradas = malloc(sizeof(uint32_t) * mem_params->levels_of_tables);
        for (uint32_t nivel = 0; nivel < mem_params->levels_of_tables; nivel++) {
            entradas[nivel] = calcular_entrada_nivel(nro_pagina, nivel);
        }

        marco = pedir_marco_a_memoria(pid, entradas, mem_params->levels_of_tables, logger, process_context);
        free(entradas);

        if (marco == -1) {
            log_error(logger, "PID: %d - Error al obtener marco desde Memoria", pid);
            return UINT32_MAX; // señal de error
        }

        tlb_agregar(pid, nro_pagina, marco);
    }

    return marco * mem_params->page_size + desplazamiento;
}