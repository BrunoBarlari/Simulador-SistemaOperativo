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

void serialize_ask_for_space(uint32_t pid, uint32_t process_size, int socket_conexion,op_code_t op_code)
{
    
    printf("[DEBUG] Kernel enviando ASK_FOR_SPACE: op_code=%d (0x%x), pid=%u, process_size=%u, socket=%d\n", op_code, op_code, pid, process_size, socket_conexion);

    // Tamaño total del paquete: op_code + pid + process_size
    const size_t package_size = sizeof(op_code_t) + sizeof(uint32_t) + sizeof(uint32_t);
    void *buffer = malloc(package_size);
    int offset = 0;

    // 1. Empaquetar el op_code
    memcpy(buffer + offset, &op_code, sizeof(op_code_t));
    offset += sizeof(op_code_t);

    // 2. Empaquetar el PID
    memcpy(buffer + offset, &pid, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    // 3. Empaquetar el tamaño del proceso
    memcpy(buffer + offset, &process_size, sizeof(uint32_t));

    // 4. Enviar el paquete completo
    send(socket_conexion, buffer, package_size, 0);

    // Liberar el buffer
    free(buffer);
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
    op_code_t op_code;

    // 1. Recibir el código de operación de la respuesta.
    ssize_t bytes_recibidos = recv(socket_conection, &op_code, sizeof(op_code_t), MSG_WAITALL);
    if (bytes_recibidos <= 0)
    {
        return false; // Error o desconexión
    }

    // 2. Verificar que la respuesta sea del tipo esperado.
    //if (op_code != ANSWER_SPACE)
    //{
        // Loggear error de protocolo
    //    return false;
    //}

    bool success;
    // 3. Recibir la respuesta booleana.
    bytes_recibidos = recv(socket_conection, &success, sizeof(bool), MSG_WAITALL);
    if (bytes_recibidos <= 0)
    {
        return false; // Error o desconexión
    }

    return success;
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

void *serialize_pid2(op_code_t op_code, uint32_t pid, int socket_conexion)
{
    t_buffer1 *buffer = malloc(sizeof(t_buffer1));
    if (!buffer)
        return NULL;

    buffer->stream_size = sizeof(uint32_t); // Solo el PID
    buffer->offset = 0;
    buffer->stream = malloc(buffer->stream_size);
    if (!buffer->stream)
    {
        free(buffer);
        return NULL;
    }

    uint32_t offset = 0;
    memcpy(buffer->stream + offset, &pid, sizeof(uint32_t));

    t_message *paquete = malloc(sizeof(t_message));
    if (!paquete)
    {
        free(buffer->stream);
        free(buffer);
        return NULL;
    }

    paquete->op_code = op_code;
    paquete->buffer = buffer;

    void *to_send = malloc(sizeof(op_code_t) + sizeof(uint32_t) + buffer->stream_size);
    if (!to_send)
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

    if (send(socket_conexion, to_send, sizeof(op_code_t) + sizeof(uint32_t) + buffer->stream_size, 0) == -1)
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

    return (void *)1;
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

io_pre_received_t *deserialize_io_request(int socket_conexion)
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

    memcpy(&pid, stream, sizeof(uint32_t));
    io->pid = pid;
    stream += sizeof(uint32_t);

    // Leer tamaño del nombre del IO
    memcpy(&io_name_size, stream, sizeof(uint32_t));
    stream += sizeof(uint32_t);

    // Asignar memoria para el nombre del IO en el struct
    io->nombre = malloc(io_name_size); // Removido el +1 para evitar buffer overrun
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
    stream += io_name_size;

    // Leer el tiempo de la operación de I/O
    memcpy(&time_size, stream, sizeof(uint32_t));
    io->time = time_size;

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

// Memory cleanup functions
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

void free_process_recv(t_process_recv *process)
{
    if (process)
    {
        if (process->pseudocode)
        {
            free(process->pseudocode);
        }
        free(process);
    }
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
