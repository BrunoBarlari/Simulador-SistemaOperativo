#ifndef CPU_COMMUNICATION_PROTOCOL_H_
#define CPU_COMMUNICATION_PROTOCOL_H_

#include <stdbool.h>
#include <stddef.h>
#include <commons/log.h>

// Define the operation codes for communication with Kernel
// These match the definitions in kernel's KernelCommunicationProtocol.h
typedef enum
{
    HANDSHAKEIO = 1,
    HANDSHAKEDISPATCH,
    HANDSHAKEINTERRUPT,

} op_code_t;

// Function prototypes for CPU communication

#endif /* CPU_COMMUNICATION_PROTOCOL_H_ */