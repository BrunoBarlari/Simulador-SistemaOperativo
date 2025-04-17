#include "../Include/IoCommunicationProtocol.h"

bool send_IoName(t_log *logger, int *socket_conexion, char *nombre_io)
{
  op_code_t op_code = HANDSHAKEIO;

  // Dereference the socket pointer to pass the actual socket value
  serialize_send_IoName(logger, nombre_io, op_code, *socket_conexion);

  return true;
}
