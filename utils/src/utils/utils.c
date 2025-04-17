#include "utils.h"

char *get_config(char *path, char *value, t_log *logger)
{
    t_config *config = config_create(path);

    if (config == NULL)
    {
        log_error(logger, "No se pudo leer el archivo de configuracion: %s", path);
        return NULL;
    }

    return config_get_string_value(config, value);
}

/*

void close_connections(t_log *logger, int socket, t_config *config)
{
    log_info(logger, "Cerrando conexiones...");
    close(socket);
    config_destroy(config);
    log_destroy(logger);
}
*/

void *serialize_message(t_log *logger, void *mensaje, uint32_t data_size, op_code_t op_code, int socket_conexion)
{
    // buffer

    t_buffer_V2 *buffer = malloc(sizeof(t_buffer_V2));

    buffer->stream_size = data_size;
    buffer->stream = malloc(buffer->stream_size);

    memcpy(buffer->stream, mensaje, data_size);

    // paquete

    t_paquete *paquete = malloc(sizeof(t_paquete));

    paquete->op_code = op_code;
    paquete->buffer = buffer;

    // a enviar

    void *to_send = malloc(buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t)); // stream + op_code + stream_size
    uint32_t offset = 0;

    memcpy(to_send + offset, &(paquete->op_code), sizeof(op_code_t));
    offset += sizeof(op_code_t);

    memcpy(to_send + offset, &(paquete->buffer->stream_size), sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(to_send + offset, paquete->buffer->stream, paquete->buffer->stream_size);

    if (send(socket_conexion, to_send, buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t), 0) == -1)
    {
        return (void *)-1;
    }

    free(to_send);
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return 0;
}

void *deserialize_message(int socket_conection, t_log *logger)
{
    op_code_t codigo_operacion;
    // uint32_t stream_size;

    // paquete

    t_paquete *paquete = malloc(sizeof(t_paquete));
    paquete->buffer = malloc(sizeof(t_buffer_V2));

    // op code

    recv(socket_conection, &codigo_operacion, sizeof(op_code_t), 0);
    paquete->op_code = codigo_operacion;

    // buffer

    recv(socket_conection, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    recv(socket_conection, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    void *stream = malloc(paquete->buffer->stream_size);
    memcpy(stream, paquete->buffer->stream, paquete->buffer->stream_size);

    //---------------------

    void *cursor = paquete->buffer->stream;
    uint32_t length;
    memcpy(&length, cursor, sizeof(uint32_t));
    cursor += sizeof(uint32_t);

    char *contenido = malloc(length);
    memcpy(contenido, cursor, length);

    log_info(logger, "El mensaje recibido es: %s", contenido);

    free(contenido);

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return 0;
}