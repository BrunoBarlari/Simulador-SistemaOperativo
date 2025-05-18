#ifndef CONNECTIONS_LIST_H_
#define CONNECTIONS_LIST_H_

#include <commons/log.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include "../../../../utils/src/utils/utils.h" // Include utils.h for the shared op_code_t enum
#include "Include/process_structure.h"
#include <commons/collections/queue.h>

typedef struct
{
    int dispatch_id;
    int interrupt_id;
    int socket_dispatch;
    int socket_interrupt;
    t_pcb *proceso_usandola;

} CPUs_conectadas_t;

#endif /* KERNEL_COMMUNICATION_PROTOCOL_H_ */