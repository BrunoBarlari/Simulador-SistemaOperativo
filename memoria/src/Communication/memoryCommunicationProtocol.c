#include "../Include/Communication/memoryCommunicationProtocol.h"

void memory_process_connections(void *args)
{
    t_conexion_args *conexion_args = (t_conexion_args *)args;
    t_log *logger = conexion_args->logger;
    int socket_conexion = conexion_args->socket_conexion;
    free(conexion_args);
    log_info(logger, "Entro al process");

    op_code_t op_code;

    while (socket_conexion != -1)
    {
        if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) == 0)
        {
            log_error(logger, "Error al recibir el mensaje del cliente, desconectando...");
            return;
        }

        switch (op_code)
        {
        case KERNEL_MODULE:

            log_info(logger, "Kernel conectado");

            // deserialize_message(socket_conexion, logger);

            // log_info(logger, "Handshake de %s recibido", name);
            break;

        case HANDSHAKEMEMORIA:

            log_info(logger, "CPU conectado");
            break;

        case ASK_FOR_SPACE:
            // deserialize usa ANSWER_SPACE para responder

        case SYS_DUMP_MEMORY:
            // usar SYS_DUMP_MEMORY_OK o SYS_DUMP_MEMORY_BAD para el send

        case SYS_EXIT:
            // usar MEMORY_ENDED_PROCESS para el send

        case INIT_PROC:
            // crear las metricas y agregarlo a la lista llamar una funcion que lo agregue en memoria efectivamente y enviar un ok como rpta

        case SUSP_PROCESS:
            // liberar su espacio en memoria, escribiendo en SWAP solamente la información necesaria

        case DES_SUSP_PROCESS:
            // En caso de que se cuente con el tamaño necesario, el módulo memoria deberá leer el contenido del archivo SWAP correspondiente al proceso a des-suspender, escribirlo en los marcos asignados, liberar el espacio en SWAP, actualizar las estructuras administrativas necesarias y, por último, enviar como respuesta un mensaje de ‘OK’.

        default:

            log_error(logger, "Error: op_code no reconocido");
            break;
        }
    }
}
