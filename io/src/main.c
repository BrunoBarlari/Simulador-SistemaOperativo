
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

    op_code_t op_code = HANDSHAKE;

    send(socket_client, 1, sizeof(op_code_t), 0);
}
