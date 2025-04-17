#ifndef CPU_CONNECTIONS_H_
#define CPU_CONNECTIONS_H_

#include <commons/log.h>
#include "../cpu_config.h"

// Function prototypes for CPU connections
int connect_to_kernel_dispatch(t_log *logger, t_cpu_config *config);
int connect_to_kernel_interrupt(t_log *logger, t_cpu_config *config);
int connect_to_memory(t_log *logger, t_cpu_config *config);

#endif /* CPU_CONNECTIONS_H_ */