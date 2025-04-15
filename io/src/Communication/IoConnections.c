// void handle_kernel_messages(t_log *logger, int socket_kernel)
// {
//     op_code_t op_code;
//     while (1)
//     {
//         if (recv(socket_kernel, &op_code, sizeof(op_code), MSG_WAITALL) != sizeof(op_code))
//         {
//             log_info(logger, "El Kernel se desconectó.");
//             close(socket_kernel);
//             return;
//         }

//         switch (op_code)
//         {
//         case HANDSHAKE:
//             log_info(logger, "Handshake recibido del Kernel.");
//             //TODO: Funcion para deserializar el handshake y guardar la info en la estructura de datos correspondiente
//             break;

//         case -1:
//             log_error(logger, "Error detectado en la comunicación con Kernel.");
//             close(socket_kernel);
//             return;

//         default:
//             log_warning(logger, "Se recibió un código de operación desconocido: %d", op_code);
//             break;
//         }
//     }
// }