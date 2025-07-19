// #include "Include/Communication/CpuConnections.h"
// #include "Include/Communication/CpuMessageSerialization.h"
// #include "Include/Instrucitions_process/cycle_process.h"
// #include "Include/Instrucitions_process/mmu_module.h"
// #include "Include/cpu_main.h"
// #include "Include/Communication/CpuCommunicationProtocol.h"
// #include <stdlib.h>
// #include <string.h>
// #include <sys/socket.h>

// int pedir_marco_a_memoria(uint32_t* entradas, uint32_t niveles, t_cycle_process* process_context) {
//     t_mmu_request request;
//     request.pid = process_context->PID;
//     request.levels = niveles;
//     request.entries = malloc(sizeof(uint32_t) * niveles);
//     memcpy(request.entries, entradas, sizeof(uint32_t) * niveles);

//     void* stream;
//     uint32_t size;
//     serialize_mmu_request(&request, &stream, &size);

//     op_code_t op = MMU_ADDRESS_TRANSLATION;

//     // Enviar op_code
//     if (send(process_context->socket_memoria, &op, sizeof(op_code_t), 0) <= 0) {
//         log_error(process_context->logger, "Fallo al enviar op_code a Memoria");
//         free(request.entries);
//         free(stream);
//         return -1;
//     }

//     // Enviar tamaño del stream
//     if (send(process_context->socket_memoria, &size, sizeof(uint32_t), 0) <= 0) {
//         log_error(process_context->logger, "Fallo al enviar tamaño del mensaje a Memoria");
//         free(request.entries);
//         free(stream);
//         return -1;
//     }

//     // Enviar payload serializado
//     if (send(process_context->socket_memoria, stream, size, 0) <= 0) {
//         log_error(process_context->logger, "Fallo al enviar payload a Memoria");
//         free(request.entries);
//         free(stream);
//         return -1;
//     }

//     free(request.entries);
//     free(stream);

//     // Recibir respuesta (marco)
//     uint32_t marco;
//     int bytes = recv(process_context->socket_memoria, &marco, sizeof(uint32_t), MSG_WAITALL);
//     if (bytes <= 0) {
//         log_error(process_context->logger, "Fallo al recibir marco desde Memoria");
//         return -1;
//     }

//     return (int)marco;
// }
