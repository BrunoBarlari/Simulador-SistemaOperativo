#include "Include/Instrucitions_process/mmu_module.h"

uint32_t address_traductor(uint32_t direccion_logica, t_cycle_process *process_context)
{
    // 1. Calcular nro_pagina y desplazamiento
    uint32_t nro_pagina = direccion_logica / mem_params->page_size;
    uint32_t desplazamiento = direccion_logica % mem_params->page_size;


}