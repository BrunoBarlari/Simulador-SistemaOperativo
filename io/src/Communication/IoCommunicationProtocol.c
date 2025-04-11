

bool send_handshake(int socket_conexion, t_log *logger)
{
  op_code_t op_code = HANDSHAKE;
  size_t bytes = send(socket_conexion, &op_code, sizeof(op_code_t), 0);
  if (bytes == -1)
  {
    log_error(logger, "Error al enviar el handshake");
    return false;
  }
  log_info(logger, "Handshake enviado exitosamente");
  return true;
}