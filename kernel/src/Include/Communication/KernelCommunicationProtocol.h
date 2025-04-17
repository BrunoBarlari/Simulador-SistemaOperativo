#ifndef KERNEL_COMMUNICATION_PROTOCOL_H_
#define KERNEL_COMMUNICATION_PROTOCOL_H_

#include <commons/log.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum

int setup_signal_handlers(t_log *logger);
void wait_for_exit_signal(void);
void process_kernel_connections(void *args);

#endif /* KERNEL_COMMUNICATION_PROTOCOL_H_ */