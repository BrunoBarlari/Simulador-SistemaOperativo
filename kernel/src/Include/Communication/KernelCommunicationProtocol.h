#ifndef KERNElCOMMUNICATIONPROTOCOL_H_
#define KERNElCOMMUNICATIONPROTOCOL_H_

#include "../../utils/src/utils/Server/include/server_connection.h"
#include "../../io/src/Include/IoMessageSerialization.h"
#include "../../io/src/Include/IoCommunicationProtocol.h"
#include "../../io/src/Include/IoConnections.h"
#include "../../kernel/src/Include/Communication/KernelMessagSerialization.h"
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

#endif