#include <utils/Client/include/client_connection.h>

int main(int argc, char *argv[])
{

    op_code_t op_code;

    t_log *logger = log_create("client.log", "Client", 1, LOG_LEVEL_INFO);

    int socket_client = create_socket_client(logger, "127.0.0.1", "8080");

    send(socket_client, HANDSHAKE, sizeof(op_code_t), 0);
    
}
