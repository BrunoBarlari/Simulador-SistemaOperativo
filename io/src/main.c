
#include "./utils/Client/include/client_connection.h"

int main(int argc, char *argv[])
{
    t_log *logger = log_create("IO.log", "IO", 1, LOG_LEVEL_INFO);
    if (logger == NULL)
    {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }

    int socket_client = create_socket_client(logger, "127.0.0.1", "8003");

    op_code_t rpta;
    op_code_t op_code_falso = HANDSHAKE;
    
    size_t bytes;
    

    bytes= send(socket_client, &op_code_falso, sizeof(op_code_t), 0);
    bytes = recv(socket_client, &rpta, sizeof(op_code_t), MSG_WAITALL);
    log_info(logger,"HANDSHAKE recibido exitosamente, ya puede empezar a trabajar");
}
