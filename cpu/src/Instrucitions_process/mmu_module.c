#include "Include/Instrucitions_process/mmu_module.h"

uint32_t address_traductor(uint32_t direccion_logica, int pid, int tamanio_pagina, int entradas_por_tabla, int cantidad_niveles, t_log *logger, struct t_cycle_process *process_context)
{
    // 1. Calcular nro_pagina y desplazamiento
    uint32_t nro_pagina = direccion_logica / tamanio_pagina;
    uint32_t desplazamiento = direccion_logica % tamanio_pagina;

    // 2. Consultar TLB
    int marco = tlb_buscar(pid, nro_pagina, logger);
    if (marco != -1)
    {
        log_debug(logger, "PID: %d - TLB HIT - Pagina: %u", pid, nro_pagina);
    }
    else
    {
        log_debug(logger, "PID: %d - TLB MISS - Pagina: %u", pid, nro_pagina);

        // 3. Calcular entradas de cada nivel
        uint32_t *entradas = malloc(sizeof(uint32_t) * cantidad_niveles);
        for (int x = 1; x <= cantidad_niveles; x++)
        {
            entradas[x - 1] = (nro_pagina / (uint32_t)pow(entradas_por_tabla, cantidad_niveles - x)) % entradas_por_tabla;
        }

        // 4. Pedir marco a Memoria (deberías implementar esta función)
        marco = pedir_marco_a_memoria(pid, entradas, cantidad_niveles, process_context);

        log_debug(logger, "PID: %d - OBTENER MARCO - Página: %u - Marco: %d", pid, nro_pagina, marco);

        // 5. Actualizar TLB
        tlb_agregar(pid, nro_pagina, marco);
        free(entradas);
    }

    // 6. Calcular dirección física
    uint32_t direccion_fisica = marco * tamanio_pagina + desplazamiento;
    return direccion_fisica;
}