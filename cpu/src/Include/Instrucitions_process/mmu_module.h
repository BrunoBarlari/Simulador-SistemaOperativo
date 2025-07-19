#ifndef MMU_MODULE_H
#define MMU_MODULE_H
#include "Include/cpu_main.h"
#include "Include/Communication/CpuMessageSerialization.h"
#include "../../utils/src/utils/utils.h"

uint32_t address_traductor(uint32_t direccion_logica, t_cycle_process* process_context);

/*typedef struct
{   
} t_logical_address;
*/


#endif // MMU_MODULE_H