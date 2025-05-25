#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>
#include "Include/memory_config.h"
#include "../../utils/src/utils/utils.h"

// Deserializa la petición del kernel solicitando espacio
uint32_t deserialize_ask_for_space(int socket_connection) {
    uint32_t process_size;
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer_V2));

    // Recibir primero el tamaño del buffer
    recv(socket_connection, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    
    // Reservar memoria y recibir el contenido del buffer
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    recv(socket_connection, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    // Extraer process_size del stream recibido
    void* stream = paquete->buffer->stream;
    memcpy(&process_size, stream, sizeof(uint32_t));

    // Liberar memoria reservada
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return process_size;
}

// Serializa y envía la respuesta al kernel
void serialize_answer_space(bool answer, int socket_connection) {
    t_buffer_V2* buffer = malloc(sizeof(t_buffer_V2));
    
    buffer->stream_size = sizeof(uint32_t);  // Enviamos bool como uint32_t para evitar problemas de tamaño
    buffer->stream = malloc(buffer->stream_size);
    
    uint32_t answer_uint = answer ? 1 : 0;   // Convertir bool a uint32_t (0 o 1)
    
    // Copiar el valor en el stream
    memcpy(buffer->stream, &answer_uint, sizeof(uint32_t));
    
    // Crear el paquete de mensaje
    t_paquete* paquete = malloc(sizeof(t_paquete));
    paquete->op_code = ANSWER_SPACE;
    paquete->buffer = buffer;
    
    // Calcular tamaño total y crear buffer final para enviar
    void* to_send = malloc(buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t));
    uint32_t offset = 0;
    
    // Copiar el código de operación
    memcpy(to_send + offset, &(paquete->op_code), sizeof(op_code_t));
    offset += sizeof(op_code_t);
    
    // Copiar el tamaño del buffer
    memcpy(to_send + offset, &(paquete->buffer->stream_size), sizeof(uint32_t));
    offset += sizeof(uint32_t);
    
    // Copiar el contenido del buffer (valor booleano en uint32_t)
    memcpy(to_send + offset, paquete->buffer->stream, paquete->buffer->stream_size);
    
    // Enviar el mensaje
    send(socket_connection, to_send, buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t), 0);

    // Liberar memoria reservada
    free(to_send);
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);
}

// Función principal que maneja la solicitud
void handle_ask_for_space(int socket_connection) {
    // Aquí decides el booleano que querés enviar (ejemplo: true)
    bool response = true;
    serialize_answer_space(response, socket_connection);
}
