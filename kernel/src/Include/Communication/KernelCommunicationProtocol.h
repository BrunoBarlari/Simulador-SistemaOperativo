#ifndef KERNEL_COMMUNICATION_PROTOCOL_H_
#define KERNEL_COMMUNICATION_PROTOCOL_H_

#include <commons/log.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum
#include "Include/Communication/KernelMessagSerialization.h"
#include "Include/Planificadores/long_term_scheduler.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/socket.h>
#include "Include/Communication/KernelConnections.h"
// Include semaphores
#include <semaphore.h>
#include "Include/state_managment.h"
#include "Include/Communication/cpu_connections_list.h"
#include "Include/Communication/io_connections_list.h"
#include "Include/kernel_structure.h"
#include "Include/kernel_config.h"
#include "Include/Communication/Kernel_keyboard_signal_handlers.h"

int setup_signal_handlers(t_log *logger);
void wait_for_exit_signal(void);
void process_kernel_connections(void *args);

#endif /* KERNEL_COMMUNICATION_PROTOCOL_H_ */