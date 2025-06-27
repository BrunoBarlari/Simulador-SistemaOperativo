#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>
#include "Include/memory_config.h"
#include "../../utils/src/utils/utils.h"

// Deserializa la petición del kernel solicitando espacio
uint32_t deserialize_ask_for_space(int socket_connection, op_code_t* received_op_code) {
    uint32_t process_size;
    
    // Debug: mostrar qué estamos esperando recibir
    printf("[DEBUG] Memoria deserializando ASK_FOR_SPACE\n");
    
    // El op_code ya fue leído en el bucle principal, solo necesitamos leer:
    // [stream_size: uint32_t] + [stream: uint32_t]
    uint32_t stream_size;
    
    // Recibir el tamaño del stream
    if (recv(socket_connection, &stream_size, sizeof(uint32_t), 0) <= 0) {
        printf("[DEBUG] Memoria error al recibir stream_size\n");
        return 0;
    }
    
    printf("[DEBUG] Memoria recibió stream_size: %u\n", stream_size);
    
    // Recibir el contenido del stream
    void* stream = malloc(stream_size);
    if (recv(socket_connection, stream, stream_size, 0) <= 0) {
        printf("[DEBUG] Memoria error al recibir stream\n");
        free(stream);
        return 0;
    }

    // Extraer process_size del stream recibido
    memcpy(&process_size, stream, sizeof(uint32_t));
    
    printf("[DEBUG] Memoria extrajo process_size: %u\n", process_size);

    // Liberar memoria reservada
    free(stream);
    
    stream = NULL;
    log_info("El tamano del proceso es: %u", process_size);
    return process_size;
}

// Serializa y envía la respuesta al kernel
void serialize_answer_space(bool answer, int socket_connection) {
    // Enviar op_code primero
    op_code_t op_code = ANSWER_SPACE;
    send(socket_connection, &op_code, sizeof(op_code_t), 0);
    
    // Enviar bool directamente (formato que espera el kernel)
    send(socket_connection, &answer, sizeof(bool), 0);
    
    // Log para verificación
    printf("[DEBUG] Memoria enviando respuesta: op_code=%d, answer=%s\n", 
           op_code, answer ? "true" : "false");
}
