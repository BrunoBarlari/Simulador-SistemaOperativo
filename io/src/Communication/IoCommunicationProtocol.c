#include "../Include/IoCommunicationProtocol.h"

bool send_IoName(t_log *logger, int *socket_conexion, char *nombre_io)
{
  op_code_io_t op_code = HANDSHAKE;

  if (serialize_send_IoName(logger, nombre_io, op_code, socket_conexion) == -1)
  {
    log_error(logger, "Error al enviar el nombre del IO al Kernel");
    return false;
  }

  return true;
}
