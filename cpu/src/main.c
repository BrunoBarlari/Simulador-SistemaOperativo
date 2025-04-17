#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>

#include "utils/Client/include/client_connection.h"
#include "Include/cpu_config.h"
#include "Include/Communication/CpuCommunicationProtocol.h"
#include "Include/Communication/CpuConnections.h"

int main(int argc, char *argv[])
{
    int socket_dispatch;
    int socket_interrupt;
    int socket_memoria;

    t_log *logger = log_create("Cpu.log", "CPU", 1, LOG_LEVEL_INFO);

    // Cargar configuración desde archivo
    t_cpu_config *config = cargar_configuracion_cpu("src/configs.config", logger);
    if (config == NULL)
    {
        log_error(logger, "Error al cargar la configuración. Finalizando CPU.");
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Establecer nivel de log según configuración
    log_destroy(logger);
    logger = log_create("Cpu.log", "CPU", 1, log_level_from_string(config->LOG_LEVEL));

    // Conexión con el Kernel - puerto dispatch
    if (create_socket_client(logger, config->IP_KERNEL, config->PUERTO_KERNEL_DISPATCH, &socket_dispatch) == -1)
    {
        log_info(logger, "IP: %s", config->IP_KERNEL);
        log_info(logger, "Puerto: %s", config->PUERTO_KERNEL_DISPATCH);
        log_error(logger, "No se pudo establecer conexión con el Kernel (dispatch)");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Conexión con el Kernel - puerto interrupt
    if (create_socket_client(logger, config->IP_KERNEL, config->PUERTO_KERNEL_INTERRUPT, &socket_interrupt) == -1)
    {
        log_error(logger, "No se pudo establecer conexión con el Kernel (interrupt)");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    if (create_socket_client(logger, config->IP_MEMORIA, config->PUERTO_MEMORIA, &socket_memoria) == -1)
    {
        log_error(logger, "No se pudo establecer conexión con la memoria");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Conexiones establecidas con el Kernel");
    log_info(logger, "Conexiones establecidas con el Kernel");
    log_info(logger, "Conexiones establecidas con Memoria");
    log_info(logger, "Configuración cargada exitosamente");

    op_code_t hand_shake_dispatch = HANDSHAKEDISPATCH;
    op_code_t hand_shake_interrupt = HANDSHAKEINTERRUPT;
    op_code_t hand_shake_memoria = HANDSHAKEMEMORIA;

    send(socket_dispatch, &hand_shake_dispatch, sizeof(op_code_t), 0);
    log_info(logger, "HandShake de dispatch enviado");
    send(socket_interrupt, &hand_shake_interrupt, sizeof(op_code_t), 0);
    log_info(logger, "HandShake de interrupt enviado");
    send(socket_memoria, &hand_shake_memoria, sizeof(op_code_t), 0);
    log_info(logger, "HandShake a memoria enviado");

    // Aquí va el resto del código de ejecución de la CPU
    
    sleep(20);

    // Liberar recursos
    destruir_configuracion_cpu(config);
    log_destroy(logger);

    return EXIT_SUCCESS;
}
