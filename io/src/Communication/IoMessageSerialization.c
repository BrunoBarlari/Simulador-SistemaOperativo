#include "../Include/IoMessageSerialization.h"
#include <string.h>
#include <sys/socket.h>

void *serialize_send_IoName(t_log *logger, char *nombre_io, op_code_t op_code, int socket_conexion)
{
    t_buffer *buffer = malloc(sizeof(t_buffer));

    uint32_t nombre_length = strlen(nombre_io) + 1;         // +1 for null terminator
    buffer->stream_size = sizeof(uint32_t) + nombre_length; // mensaje más su tamaño
    buffer->offset = 0;
    buffer->stream = malloc(buffer->stream_size);

    //! Revisar buffer-stream si va con flecha o va stream solo
    memcpy(buffer->stream + buffer->offset, &nombre_length, sizeof(uint32_t)); // +1 for null
    buffer->offset += sizeof(uint32_t);
    memcpy(buffer->stream + buffer->offset, nombre_io, nombre_length);

    // Empaquetar el buffer en un paquete

    t_IoMessage *paquete = malloc(sizeof(t_IoMessage));

    paquete->op_code = op_code;
    paquete->buffer = buffer;

    void *to_send = malloc(buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t));
    uint32_t offset = 0;

    memcpy(to_send + offset, &(paquete->op_code), sizeof(op_code_t));
    offset += sizeof(op_code_t);

    memcpy(to_send + offset, &(paquete->buffer->stream_size), sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(to_send + offset, paquete->buffer->stream, paquete->buffer->stream_size);

    if (send(socket_conexion, to_send, buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t), 0) == -1)
    {
        return NULL;
    }

    // free(nombre_io);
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
    return buffer;
}

void buffer_destroy(t_buffer *buffer)
{
    free(buffer->stream);
    free(buffer);
}

int serialize_ended(uint32_t pid, char *device, uint32_t time, int socket_conexion)
{
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete)
        return EXIT_FAILURE;
    paquete->op_code = IO_FINISHED_OK;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer)
    {
        free(paquete);
        return EXIT_FAILURE;
    }

    uint32_t device_size = strlen(device) + 1; // +1 para el terminador nulo
    paquete->buffer->stream_size = sizeof(uint32_t) + device_size + sizeof(uint32_t);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream)
    {
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    // Serializar: [pid][device_size][device][time]
    uint32_t offset = 0;
    memcpy(paquete->buffer->stream + offset, &(pid), sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, &device_size, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, device, device_size);
    offset += device_size;
    memcpy(paquete->buffer->stream + offset, &time, sizeof(uint32_t));

    // Enviar op_code
    if (send(socket_conexion, &(paquete->op_code), sizeof(op_code_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar tamaño del stream
    if (send(socket_conexion, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar stream
    if (send(socket_conexion, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        return EXIT_FAILURE;
    }

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

void buffer_add_string(t_buffer *buffer, uint32_t length, char *string)
{
    memcpy(buffer->stream + buffer->offset, &length, sizeof(uint32_t)); // +1 for null
    buffer->offset += sizeof(uint32_t);
    memcpy(buffer->stream + buffer->offset, string, length);
    buffer->offset += length;

    free(string);
}

// Lee un string y su longitud del buffer y avanza el offset
char *buffer_read_string(t_buffer *buffer, uint32_t *length)
{
    void *stream = buffer->stream;
    uint32_t str_length;

    memcpy(&str_length, stream, sizeof(uint32_t));
    *length = str_length;

    stream += sizeof(uint32_t);
    char *name = malloc(str_length);
    memcpy(name, stream, str_length);
    return name;
}

io_pre_received_t *deserialize_io_time(int socket_conexion)
{
    io_pre_received_t *io = malloc(sizeof(io_pre_received_t));
    io->nombre = NULL;
    uint32_t time;
    uint32_t pid;
    if (io == NULL)
        return NULL;

    t_IoMessage *paquete = malloc(sizeof(t_IoMessage));
    if (paquete == NULL)
    {
        free(io);
        return NULL;
    }

    paquete->buffer = malloc(sizeof(t_buffer));
    if (paquete->buffer == NULL)
    {
        free(io);
        free(paquete);
        return NULL;
    }

    // Recibir el tamaño del buffer
    if (recv(socket_conexion, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) <= 0)
    {
        free(io);
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (paquete->buffer->stream == NULL)
    {
        free(io);
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    // Recibir el contenido del buffer
    if (recv(socket_conexion, paquete->buffer->stream, paquete->buffer->stream_size, 0) <= 0)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        free(io);
        return NULL;
    }

    void *stream = paquete->buffer->stream;

    // Deserializar time (primer parámetro)
    memcpy(&time, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    io->time = time;

    // Deserializar pid (segundo parámetro)
    memcpy(&(pid), stream, sizeof(uint32_t));
    io->pid = pid;

    // Liberar memoria del paquete
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return io;
}

// Memory cleanup function
void free_io_pre_received(io_pre_received_t *io)
{
    if (io)
    {
        if (io->nombre)
        {
            free(io->nombre);
        }
        free(io);
    }
}
