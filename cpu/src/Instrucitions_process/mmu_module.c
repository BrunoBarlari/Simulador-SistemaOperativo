// #include "Include/Instrucitions_process/mmu_module.h"

// uint32_t address_traductor(uint32_t direccion_logica, t_cycle_process *process_context)
// {
//     // 1. Calcular nro_pagina y desplazamiento
//     uint32_t nro_pagina = direccion_logica / mem_params->page_size;
//     uint32_t desplazamiento = direccion_logica % mem_params->page_size;


// }

// uint32_t address_traductor(uint32_t direccion_logica, t_cycle_process *process_context)
// {
//     // 1. Calcular nro_pagina y desplazamiento
//     uint32_t nro_pagina = direccion_logica / mem_params->page_size;
//     uint32_t desplazamiento = direccion_logica % mem_params->page_size;

//     // 2. Verificar si la página está en memoria
//     if (nro_pagina >= mem_params->pages_count || !mem_params->page_table[nro_pagina].is_present)
//     {
//         log_error(process_context->logger, "Página no está en memoria: %d", nro_pagina);
//         return -1; // Error: página no está en memoria
//     }

//     // 3. Calcular dirección física
//     uint32_t direccion_fisica = mem_params->page_table[nro_pagina].frame_number * mem_params->page_size + desplazamiento;

//     return direccion_fisica;
// }

