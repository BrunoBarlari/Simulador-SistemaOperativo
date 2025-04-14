// Aca se van a serializar los mensajes que va a enviar el Kernel
#include "../Include/Communication/KernelMessagSerialization.h"

char *deserialize_send_IoName(int socket_conection)
{
    char *name;
    uint32_t name_size;
    t_IoMessage *paquete = malloc(sizeof(t_IoMessage));
    paquete->buffer = malloc(sizeof(t_buffer));

    // Después ya podemos recibir el buffer. Primero su tamaño seguido del contenido
    recv(socket_conection, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    recv(socket_conection, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    void *stream = paquete->buffer->stream;
    memcpy(&(name_size), stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);
    name = malloc(name_size);
    memcpy(name, stream, name_size); // no se si aca perdemos memoria porque el nombre nunca se libera

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return name;
}