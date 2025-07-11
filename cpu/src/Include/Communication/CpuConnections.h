#ifndef CPU_CONNECTIONS_H_
#define CPU_CONNECTIONS_H_

#include <commons/log.h>
#include "../cpu_config.h"
#include "../../utils/src/utils/utils.h"
#include "Include/cpu_main.h"

// Function prototypes for CPU connections
int connect_to_kernel_dispatch(t_log *logger, t_cpu_config *config);
int connect_to_kernel_interrupt(t_log *logger, t_cpu_config *config);
int connect_to_memory(t_log *logger, t_cpu_config *config);

int pedir_marco_a_memoria(uint32_t pid, uint32_t* entradas, uint32_t niveles, t_log* logger, t_cycle_process* process_context);

#endif /* CPU_CONNECTIONS_H_ */