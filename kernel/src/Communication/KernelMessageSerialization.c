// Aca se van a serializar los mensajes que va a enviar el Kernel
#include "../Include/Communication/KernelMessagSerialization.h"
#include <unistd.h>

char *deserialize_send_IoName(int socket_conection)
{
    char *name;
    uint32_t name_size;

    t_message *paquete = malloc(sizeof(t_message));
    paquete->buffer = malloc(sizeof(t_buffer1));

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

void *serialize_ask_for_space(uint32_t process_size, op_code_t op_code, int socket_conexion)
{
    // Debug logging
    printf("[DEBUG] Kernel enviando ASK_FOR_SPACE: op_code=%d (0x%x), process_size=%u\n", op_code, op_code, process_size);

    t_buffer1 *buffer = malloc(sizeof(t_buffer1));

    buffer->stream_size = sizeof(u_int32_t); // mensaje más su tamaño
    buffer->offset = 0;
    buffer->stream = malloc(buffer->stream_size);

    memcpy(buffer->stream + buffer->offset, &process_size, sizeof(u_int32_t));

    // Empaquetar el buffer en un paquete

    t_message *paquete = malloc(sizeof(t_message));

    paquete->op_code = op_code;
    paquete->buffer = buffer;

    void *to_send = malloc(buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t));
    uint32_t offset = 0;

    memcpy(to_send + offset, &(paquete->op_code), sizeof(op_code_t));
    offset += sizeof(op_code_t);

    memcpy(to_send + offset, &(paquete->buffer->stream_size), sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(to_send + offset, paquete->buffer->stream, buffer->stream_size);

    // Debug: mostrar los primeros bytes que se envían
    printf("[DEBUG] Kernel enviando bytes: ");
    for (int i = 0; i < 16 && i < (buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t)); i++)
    {
        printf("%02x ", ((unsigned char *)to_send)[i]);
    }
    printf("\n");

    if (send(socket_conexion, to_send, buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t), 0) == -1)
    {
        printf("[DEBUG] Kernel error al enviar\n");
        return NULL;
    }

    printf("[DEBUG] Kernel mensaje enviado exitosamente\n");

    // Verificar estado del socket
    int error = 0;
    socklen_t len = sizeof(error);
    if (getsockopt(socket_conexion, SOL_SOCKET, SO_ERROR, &error, &len) == 0)
    {
        printf("[DEBUG] Kernel socket status: %s\n", error == 0 ? "OK" : "ERROR");
    }
    else
    {
        printf("[DEBUG] Kernel error al verificar socket\n");
    }

    // Pequeña pausa para asegurar transmisión
    usleep(1000); // 1ms de pausa

    printf("[DEBUG] Kernel esperando respuesta de memoria...\n");

    // free(nombre_io);
    free(to_send);
    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return 0;
}

void *serialize_send_process(uint32_t pid, uint32_t pc, op_code_t op_code, int socket_conexion)
{
    t_buffer1 *buffer = malloc(sizeof(t_buffer1));
    if (buffer == NULL)
        return NULL;

    buffer->stream_size = sizeof(uint32_t) + sizeof(uint32_t);
    buffer->offset = 0; // Inicializar offset aunque no lo usemos
    buffer->stream = malloc(buffer->stream_size);
    if (buffer->stream == NULL)
    {
        free(buffer);
        return NULL;
    }

    // Usamos un offset local, no en la estructura
    uint32_t offset = 0;
    memcpy(buffer->stream + offset, &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer->stream + offset, &pc, sizeof(uint32_t));

    t_message *paquete = malloc(sizeof(t_message));
    if (paquete == NULL)
    {
        free(buffer->stream);
        free(buffer);
        return NULL;
    }

    paquete->op_code = op_code;
    paquete->buffer = buffer;

    void *to_send = malloc(buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t));
    if (to_send == NULL)
    {
        free(buffer->stream);
        free(buffer);
        free(paquete);
        return NULL;
    }

    offset = 0;
    memcpy(to_send + offset, &(paquete->op_code), sizeof(op_code_t));
    offset += sizeof(op_code_t);

    memcpy(to_send + offset, &(buffer->stream_size), sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(to_send + offset, buffer->stream, buffer->stream_size);

    if (send(socket_conexion, to_send, buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t), 0) == -1)
    {
        // liberar memoria antes de salir
        free(to_send);
        free(buffer->stream);
        free(buffer);
        free(paquete);
        return NULL;
    }

    // Liberación de memoria
    free(to_send);
    free(buffer->stream);
    free(buffer);
    free(paquete);

    return (void *)1; // Retornar algo diferente a NULL para indicar éxito
}

bool deserialize_recv_ask_for_space(int socket_conection)
{
    bool answer;
    t_message *paquete = malloc(sizeof(t_message));
    paquete->buffer = malloc(sizeof(t_buffer1));

    // Después ya podemos recibir el buffer. Primero su tamaño seguido del contenido
    recv(socket_conection, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    recv(socket_conection, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    void *stream = paquete->buffer->stream;
    memcpy(&(answer), stream, sizeof(bool));

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return answer;
}

void *serialize_io_time(uint32_t time, uint32_t pid, op_code_t op_code, int socket_conexion)
{
    t_buffer1 *buffer = malloc(sizeof(t_buffer1));

    buffer->stream_size = sizeof(uint32_t) + sizeof(uint32_t); // time + pid
    buffer->offset = 0;
    buffer->stream = malloc(buffer->stream_size);

    uint32_t offset = 0;
    memcpy(buffer->stream + offset, &time, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(buffer->stream + offset, &pid, sizeof(uint32_t));

    // Empaquetar el buffer en un paquete

    t_message *paquete = malloc(sizeof(t_message));

    paquete->buffer = buffer;

    void *to_send = malloc(buffer->stream_size + sizeof(uint32_t));
    offset = 0;

    memcpy(to_send + offset, &(paquete->buffer->stream_size), sizeof(uint32_t));
    offset += sizeof(uint32_t);

    memcpy(to_send + offset, paquete->buffer->stream, buffer->stream_size);

    if (send(socket_conexion, to_send, buffer->stream_size + sizeof(uint32_t), 0) == -1)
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

void *serialize_pid(op_code_t op_code, uint32_t pid, int socket_conexion)
{
    t_buffer1 *buffer = malloc(sizeof(t_buffer1));
    if (!buffer)
        return NULL;

    buffer->stream_size = sizeof(op_code_t) + sizeof(uint32_t); // op_code + pid
    buffer->offset = 0;
    buffer->stream = malloc(buffer->stream_size);
    if (!buffer->stream)
    {
        free(buffer);
        return NULL;
    }

    uint32_t offset = 0;
    memcpy(buffer->stream + offset, &op_code, sizeof(op_code_t));
    offset += sizeof(op_code_t);
    memcpy(buffer->stream + offset, &pid, sizeof(uint32_t));

    // Empaquetar el buffer en un paquete
    t_message *paquete = malloc(sizeof(t_message));
    if (!paquete)
    {
        free(buffer->stream);
        free(buffer);
        return NULL;
    }

    paquete->buffer = buffer;

    void *to_send = malloc(buffer->stream_size + sizeof(uint32_t));
    if (!to_send)
    {
        free(buffer->stream);
        free(buffer);
        free(paquete);
        return NULL;
    }

    offset = 0;
    memcpy(to_send + offset, &(paquete->buffer->stream_size), sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(to_send + offset, paquete->buffer->stream, buffer->stream_size);

    if (send(socket_conexion, to_send, buffer->stream_size + sizeof(uint32_t), 0) == -1)
    {
        free(to_send);
        free(buffer->stream);
        free(buffer);
        free(paquete);
        return NULL;
    }

    free(to_send);
    free(buffer->stream);
    free(buffer);
    free(paquete);

    return 0;
}

// deserializa mensaje que recibe nombre del pseucodifico y tamaño del proceso (el tamanio del nombre,el char* nombre,y un int tamanio proceso)char *deserialize_send_IoName(int socket_conection)

t_process_recv *deserialize_process_recv(int socket_conection)
{
    t_process_recv *process = malloc(sizeof(t_process_recv));
    if (process == NULL)
        return NULL;

    uint32_t pseudocode_name_size;
    uint32_t process_size;

    t_message *paquete = malloc(sizeof(t_message));
    if (paquete == NULL)
    {
        free(process);
        return NULL;
    }

    paquete->buffer = malloc(sizeof(t_buffer1));
    if (paquete->buffer == NULL)
    {
        free(process);
        free(paquete);
        return NULL;
    }

    // Recibir el tamaño del buffer
    recv(socket_conection, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (paquete->buffer->stream == NULL)
    {
        free(process);
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    // Recibir el contenido del buffer
    recv(socket_conection, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    void *stream = paquete->buffer->stream;

    // Leer tamaño del nombre del pseudocódigo
    memcpy(&pseudocode_name_size, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    // Asignar memoria para el pseudocódigo en el struct
    process->pseudocode = malloc(pseudocode_name_size + 1); // +1 para null terminator
    if (process->pseudocode == NULL)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        free(process);
        return NULL;
    }

    // Copiar el nombre del pseudocódigo directamente al struct
    memcpy(process->pseudocode, stream, pseudocode_name_size);
    process->pseudocode[pseudocode_name_size] = '\0'; // Asegurar null terminator
    stream += pseudocode_name_size;

    // Leer el tamaño del proceso
    memcpy(&process_size, stream, sizeof(uint32_t));

    process->process_size = process_size;
    process->pid = 0; // Inicializar pid (será asignado por el kernel)

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return process;
}

io_pre_received_t *deserialize_io_request(socket_conexion)
{
    io_pre_received_t *io = malloc(sizeof(io_pre_received_t));
    if (io == NULL)
        return NULL;

    uint32_t io_name_size;
    uint32_t time_size;
    uint32_t pid;

    t_message *paquete = malloc(sizeof(t_message));
    if (paquete == NULL)
    {
        free(io);
        return NULL;
    }

    paquete->buffer = malloc(sizeof(t_buffer1));
    if (paquete->buffer == NULL)
    {
        free(io);
        free(paquete);
        return NULL;
    }

    // Recibir el tamaño del buffer
    recv(socket_conexion, &(paquete->buffer->stream_size), sizeof(uint32_t), 0);
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (paquete->buffer->stream == NULL)
    {
        free(io);
        free(paquete->buffer);
        free(paquete);
        return NULL;
    }

    // Recibir el contenido del buffer
    recv(socket_conexion, paquete->buffer->stream, paquete->buffer->stream_size, 0);

    void *stream = paquete->buffer->stream;

    memcpy(&pid, stream, sizeof(uint32_t));
    io->pid = pid;
    stream += sizeof(uint32_t);

    // Leer tamaño del nombre del IO
    memcpy(&io_name_size, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    // Asignar memoria para el nombre del IO en el struct
    io->nombre = malloc(io_name_size + 1); // +1 para null terminator
    if (io->nombre == NULL)
    {
        free(paquete->buffer->stream);
        free(paquete->buffer);
        free(paquete);
        free(io);
        return NULL;
    }

    // Copiar el nombre del IO directamente al struct
    memcpy(io->nombre, stream, io_name_size);
    io->nombre[io_name_size] = '\0'; // Asegurar null terminator
    stream += io_name_size;

    // Leer el tiempo de la operación de I/O
    memcpy(&time_size, stream, sizeof(uint32_t));
    io->time = time_size;

    // Leer el proceso asociado (si es necesario)

    // Aquí podrías agregar lógica para leer un proceso si es parte del mensaje

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return io;
}

void *serialize_send_pseudocode(op_code_t op_code, uint32_t pid, char *pseudocodefile, uint32_t size, int socket_conexion)
{
    uint32_t pseudocode_size = strlen(pseudocodefile) + 1; // +1 para null terminator

    t_buffer1 *buffer = malloc(sizeof(t_buffer1));
    if (!buffer)
        return NULL;

    buffer->stream_size = sizeof(uint32_t) + pseudocode_size + sizeof(uint32_t) + sizeof(uint32_t); // pid + pseudocode_size + pseudocodefile+ size
    buffer->offset = 0;
    buffer->stream = malloc(buffer->stream_size);
    if (!buffer->stream)
    {
        free(buffer);
        return NULL;
    }

    uint32_t offset = 0;

    // Copiar pid
    memcpy(buffer->stream + offset, &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // Copiar tamaño del pseudocodefile
    memcpy(buffer->stream + offset, &pseudocode_size, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // Copiar pseudocodefile
    memcpy(buffer->stream + offset, pseudocodefile, pseudocode_size);
    offset += pseudocode_size;

    memcpy(buffer->stream + offset, &size, sizeof(uint32_t));

    // Empaquetar el buffer en un paquete
    t_message *paquete = malloc(sizeof(t_message));
    if (!paquete)
    {
        free(buffer->stream);
        free(buffer);
        return NULL;
    }

    paquete->op_code = op_code;
    paquete->buffer = buffer;

    void *to_send = malloc(buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t));
    if (!to_send)
    {
        free(buffer->stream);
        free(buffer);
        free(paquete);
        return NULL;
    }

    offset = 0;

    // Copiar op_code
    memcpy(to_send + offset, &(paquete->op_code), sizeof(op_code_t));
    offset += sizeof(op_code_t);

    // Copiar tamaño del buffer
    memcpy(to_send + offset, &(paquete->buffer->stream_size), sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // Copiar contenido del buffer
    memcpy(to_send + offset, paquete->buffer->stream, buffer->stream_size);

    if (send(socket_conexion, to_send, buffer->stream_size + sizeof(op_code_t) + sizeof(uint32_t), 0) == -1)
    {
        free(to_send);
        free(buffer->stream);
        free(buffer);
        free(paquete);
        return NULL;
    }

    // Liberación de memoria
    free(to_send);
    free(buffer->stream);
    free(buffer);
    free(paquete);

    return (void *)1; // Retornar algo diferente a NULL para indicar éxito
}

// io_received_t *deserialize_io_time(int socket_conexion)
// {
//     io_received_t *io_time = malloc(sizeof(io_received_t));
//     if (io_time == NULL)
//         return NULL;

//     t_message *paquete = malloc(sizeof(t_message));
//     if (paquete == NULL)
//     {
//         free(io_time);
//         return NULL;
//     }

//     paquete->buffer = malloc(sizeof(t_buffer1));
//     if (paquete->buffer == NULL)
//     {
//         free(io_time);
//         free(paquete);
//         return NULL;
//     }

//     // Recibir el tamaño del buffer
//     if (recv(socket_conexion, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) <= 0)
//     {
//         free(io_time);
//         free(paquete->buffer);
//         free(paquete);
//         return NULL;
//     }

//     paquete->buffer->stream = malloc(paquete->buffer->stream_size);
//     if (paquete->buffer->stream == NULL)
//     {
//         free(io_time);
//         free(paquete->buffer);
//         free(paquete);
//         return NULL;
//     }

//     // Recibir el contenido del buffer
//     if (recv(socket_conexion, paquete->buffer->stream, paquete->buffer->stream_size, 0) <= 0)
//     {
//         free(paquete->buffer->stream);
//         free(paquete->buffer);
//         free(paquete);
//         free(io_time);
//         return NULL;
//     }

//     void *stream = paquete->buffer->stream;

//     // Deserializar time (primer parámetro)
//     memcpy(&(io_time->time), stream, sizeof(uint32_t));
//     stream += sizeof(uint32_t);

//     // Deserializar pid (segundo parámetro)
//     memcpy(&(io_time->process->pid), stream, sizeof(uint32_t));

//     // Liberar memoria del paquete
//     free(paquete->buffer->stream);
//     free(paquete->buffer);
//     free(paquete);

//     return io_time;
// }
