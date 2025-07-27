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


uint32_t obtener_marco_memoria(uint32_t nro_pagina, t_cycle_process* process_context) {
    uint32_t* entradas = malloc(sizeof(uint32_t) * mem_params->levels_of_tables);
    if (!entradas) {
        log_error(process_context->logger, "PID: %d - Error de malloc para entradas", process_context->PID);
        return EXIT_FAILURE;
    }

    for (uint32_t nivel = 0; nivel < mem_params->levels_of_tables; nivel++) {
        entradas[nivel] = calcular_entrada_nivel(nro_pagina, nivel);
        log_debug(process_context->logger,"PID: %d - Entrada nivel %u: %u", process_context->PID, nivel, entradas[nivel]);
    }

    int marco = serialize_mmu_request(entradas, mem_params->levels_of_tables, process_context);
    free(entradas);

    if (marco == -1 || marco == UINT32_MAX) {
        log_error(process_context->logger, "PID: %d - Error al obtener marco desde Memoria", process_context->PID);
        return EXIT_FAILURE; // señal de error
    }
    
    if (tlb_is_enabled())
        // Agregar entrada a TLB
        tlb_add(process_context->PID, nro_pagina, marco);
    // log obligatorio: Obtener Marco: “PID: <PID> - OBTENER MARCO - Página: <NUMERO_PAGINA> - Marco: <NUMERO_MARCO>”.
    log_info(process_context->logger, "PID: %d - OBTENER MARCO - Página: %u - Marco: %u", process_context->PID, nro_pagina, marco);

    return marco;
}

uint32_t address_traductor(uint32_t nro_pagina, uint32_t desplazamiento, t_cycle_process* process_context) {
    
    uint32_t marco;
    if(tlb_is_enabled()){
        marco = tlb_search(process_context->PID, nro_pagina, process_context->logger);
        log_debug(process_context->logger, "PID: %d - TLB buscar - Página: %u, *** MARCO (address_trad): %d ***", process_context->PID, nro_pagina, marco);
        if (marco != -1 ) {
            log_info(process_context->logger, "PID: %d - TLB HIT - Página: %u", process_context->PID, nro_pagina);
        } else {
            log_info(process_context->logger, "PID: %d - TLB MISS - Página: %u", process_context->PID, nro_pagina);
            marco = obtener_marco_memoria(nro_pagina, process_context);
            if (marco != -1 && marco != UINT32_MAX) {
                tlb_add(process_context->PID, nro_pagina, marco); //  
            }
        }
    }
    else{
       log_debug(process_context->logger, "PID: %d - TLB deshabilitada, obteniendo marco directamente de memoria", process_context->PID);
       marco = obtener_marco_memoria(nro_pagina, process_context);
    }
    return marco * mem_params->page_size + desplazamiento;
}