#include "utils/connections.h"

int main()
{
    int socket_escucha = crear_socket_escucha("8080");

    // Aquí puedes agregar más lógica para aceptar conexiones, etc.

    close(socket_escucha);
    return 0;
}