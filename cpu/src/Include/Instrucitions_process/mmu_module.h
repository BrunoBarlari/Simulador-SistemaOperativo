#ifndef MMU_MODULE_H
#define MMU_MODULE_H
#include "Include/cpu_main.h"
#include "Include/Communication/CpuMessageSerialization.h"
#include "../../utils/src/utils/utils.h"

uint32_t address_traductor(uint32_t nro_pagina, uint32_t desplazamiento, t_cycle_process* process_context);
uint32_t calcular_nro_pagina(uint32_t dir_logica);
uint32_t calcular_desplazamiento(uint32_t dir_logica);
/*typedef struct
{   
} t_logical_address;
*/


#endif // MMU_MODULE_H