#ifndef MMU_MODULE_H
#define MMU_MODULE_H
#include "Include/cpu_main.h"
#include "../../utils/src/utils/utils.h"

uint32_t address_traductor(uint32_t direccion_logica, uint32_t pid, t_log* logger, t_cycle_process* process_context);

/*typedef struct
{   
} t_logical_address;
*/


#endif // MMU_MODULE_H