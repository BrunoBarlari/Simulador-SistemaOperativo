#ifndef KERNEL_COMMUNICATION_PROTOCOL_H_
#define KERNEL_COMMUNICATION_PROTOCOL_H_

#include <commons/log.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>

typedef enum
{
    HANDSHAKEIO = 1,
    HANDSHAKEDISPATCH,
    HANDSHAKEINTERRUPT,

} op_code_t;

int setup_signal_handlers(t_log *logger);
void wait_for_exit_signal(void);
void process_kernel_connections(void *args);

#endif /* KERNEL_COMMUNICATION_PROTOCOL_H_ */