#include "./Include/IoMessageSerialization.h"

void *serialize_send_IoName(t_log *logger, char *nombre_io, op_code_t op_code, int socket_conexion)
{
    t_buffer *buffer = malloc(sizeof(t_buffer));

    uint32_t nombre_length = strlen(nombre_io) + 1; // +1 for null terminator
    buffer->stream_size = uint32_t + nombre_length; // mensaje más su tamaño
    buffer->offset = 0;
    buffer->stream = malloc(buffer->stream_size);

    //! Revisar buffer-stream si va con flecha o va stream solo
    memcpy(buffer->stream + buffer->offset, &nombre_length, sizeof(uint32_t)); // +1 for null
    buffer->offset += sizeof(uint32_t);
    memcpy(buffer->stream + buffer->offset, nombre_io, nombre_length);

    free(nombre_io);

    // Empaquetar el buffer en un paquete

    t_IoMessage *paquete = malloc(sizeof(t_IoMessage));

    paquete->op_code = op_code;
    paquete->buffer = buffer;

    void *to_send = malloc(buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t));
    size_t offset = 0;

    memcpy(to_send + offset, &(paquete->op_code), sizeof(op_code_t));
    offset += sizeof(op_code_t);

    memcpy(to_send + offset, &(paquete->buffer->stream_size), sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(to_send + offset, paquete->buffer->stream, paquete->buffer->stream_size);

    if (send(socket_conexion, to_send, buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t), 0) == -1)
    {
        return -1;
    }

    free(to_send);
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return 0;
}

t_buffer *buffer_create(uint32_t size)
{
    t_buffer *buffer = malloc(sizeof(t_buffer));
    buffer->stream_size = size;
    buffer->offset = 0;
    buffer->stream = malloc(buffer->stream_size);
}

void buffer_destroy(t_buffer *buffer)
{
    free(buffer->stream);
    free(buffer);
}

void buffer_add_string(t_buffer *buffer, uint32_t length, char *string)
{
    memcpy(buffer->stream + buffer->offset, &length, sizeof(uint32_t)); // +1 for null
    buffer->offset += sizeof(uint32_t);
    memcpy(buffer->stream + buffer->offset, nombre_io, nombre_length);
    buffer->offset += length;

    free(nombre_io);
}

char* deserialize_send_IoName(int socket_conection)
{

    t_IoMessage *paquete = malloc(sizeof(t_IoMessage));
    paquete->buffer = malloc(sizeof(t_buffer));

    // Después ya podemos recibir el buffer. Primero su tamaño seguido del contenido
    recv(socket_conection, &(paquete->buffer->stream_size), sizeof(uint32_t), 0); //
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    recv(socket_conection, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    char* name;


    return name;
    

        
    
}
