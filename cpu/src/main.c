#include <utils/Client/include/client_connection.h>

int main(int argc, char *argv[])
{
    t_log *logger = log_create("Cpu.log", "CPU", 1, LOG_LEVEL_INFO);
    int socket_dispatch;
    int socket_interrupt;

    char *ip_kernel = get_config("src/configs.config", "IP_KERNEL", logger);
    char *puerto_kernel_dispatch = get_config("src/configs.config", "PUERTO_KERNEL_DISPATCH", logger);
    char *puerto_kernel_interrpupt = get_config("src/configs.config", "PUERTO_KERNEL_INTERRUPT", logger);

    create_socket_client(logger, ip_kernel, puerto_kernel_dispatch, &socket_dispatch);

    create_socket_client(logger, ip_kernel, puerto_kernel_interrpupt, &socket_interrupt);

    op_code_t hand_shake_dispatch = HANDSHAKEDISPATCH;
    op_code_t hand_shake_interrpupt = HANDSHAKEINTERRUPT;

    send(socket_dispatch, &hand_shake_dispatch, sizeof(op_code_t), 0);
    log_info(logger,"HandShake de dispatch enviado");
    send(socket_interrupt, &hand_shake_interrpupt, sizeof(op_code_t), 0);
    log_info(logger,"HandShake de interrupt enviado");

    sleep(20);
}
