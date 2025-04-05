#include "utils/connections.h"

int main()
{
    t_log *logger = log_create("connections.log", "Main: ", 1, LOG_LEVEL_INFO);

    int socket_escucha = crear_socket_servidor(logger, "8080");

    log_info(logger, "EL socket asignado es: %d", socket_escucha);
    // Aquí puedes agregar más lógica para aceptar conexiones, etc.

    close(socket_escucha);


    log_destroy(logger);

    return 0;
}