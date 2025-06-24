#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <commons/log.h>

#include "Include/memory_config.h"
#include "Include/memory_instructions.h"
#include "utils/Server/include/server_connection.h"

int main(int argc, char *argv[])
{

    const char *instructionFile = argv[1];
    int numInstructions;
    Instruction instructions[MAX_INSTRUCTIONS];

    t_log *logger = log_create("Memory.log", "Memory", 1, LOG_LEVEL_DEBUG);
    if (logger == NULL)
    {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }

    // Cargar configuración desde archivo
    t_memory_config *config = cargar_configuracion_memoria("Configs/configs.config", logger);
    if (config == NULL)
    {
        log_error(logger, "Error al cargar la configuración. Finalizando Memoria.");
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Establecer nivel de log según configuración
    log_destroy(logger);
    logger = log_create("Memory.log", "Memory", 1, log_level_from_string(config->LOG_LEVEL));

    log_debug(logger, "Configuración cargada exitosamente");
    log_debug(logger, "Puerto de escucha: %s", config->PUERTO_ESCUCHA);
    log_debug(logger, "Tamaño de memoria: %s bytes", config->TAM_MEMORIA);
    log_debug(logger, "Tamaño de página: %s bytes", config->TAM_PAGINA);

    int socket_servidor = create_socket_server(logger, "127.0.0.1", config->PUERTO_ESCUCHA);
    if (socket_servidor == -1)
    {
        log_error(logger, "Error al crear el socket servidor");
        destruir_configuracion_memoria(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_debug(logger, "Servidor iniciado, esperando conexiones...");

    while (handle_clients(logger, socket_servidor))
    {
        // Manejo de clientes
    }

    // Verifica los argumentos de la línea de comandos
    if (argc != 2)
    {
        fprintf(stderr, "Uso: %s <archivo_instrucciones>\n", argv[0]);
        return EXIT_FAILURE;
    }
    // Lee las instrucciones del archivo
    if (readInstructionsFromFile(instructionFile, instructions, &numInstructions, logger) != 0)
    {
        log_error(logger, "Error al leer las instrucciones del archivo");
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    int socket_memoria_cpu = 1; // Simula el socket de comunicación con la CPU

    // Simular la interacción con la CPU
    getInstruction(socket_memoria_cpu, instructions, numInstructions, logger);

    // Liberar recursos
    destruir_configuracion_memoria(config);
    log_destroy(logger);
    return EXIT_SUCCESS;
}