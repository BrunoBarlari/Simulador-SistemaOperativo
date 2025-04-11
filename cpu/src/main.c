#include <utils/Client/include/client_connection.h>

int main(int argc, char *argv[])
{
    op_code_t op_code;

    t_log *logger = log_create("client.log", "Client", 1, LOG_LEVEL_INFO);

    int socket_dispatch = create_socket_client(logger, "127.0.0.1", "8001");

    int socket_interrupt = create_socket_client(logger, "127.0.0.1", "8004");

    
}
