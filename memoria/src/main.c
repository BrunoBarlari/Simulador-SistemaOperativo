#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <commons/log.h>

#include "Include/memory_config.h"
#include "Include/memory_structure.h"
#include "Include/Communication/memoryConnections.h"
#include "Include/Communication/memoryCommunicationProtocol.h"
#include "Include/globals.h"

// Variables globales
memory_module_t* g_memory_module = NULL;
static t_log* g_logger = NULL;
static int g_server_socket = -1;
static bool g_server_running = true;

// Función para manejar señales de terminación
void signal_handler(int signal) {
    if (signal == SIGINT || signal == SIGTERM) {
        log_info(g_logger, "Señal de terminación recibida. Cerrando servidor...");
        g_server_running = false;
        
        if (g_server_socket != -1) {
            close(g_server_socket);
        }
    }
}

// Función para configurar el manejo de señales
void setup_signal_handlers() {
    signal(SIGINT, signal_handler);
    signal(SIGTERM, signal_handler);
}

// Función para crear el socket servidor
int create_server_socket(const char* port, t_log* logger) {
    int server_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (server_socket == -1) {
        log_error(logger, "Error al crear socket servidor");
        return -1;
    }
    
    // Configurar opciones del socket
    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        log_error(logger, "Error al configurar opciones del socket");
        close(server_socket);
        return -1;
    }
    
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(atoi(port));
    
    if (bind(server_socket, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        log_error(logger, "Error al hacer bind del socket");
        close(server_socket);
        return -1;
    }
    
    if (listen(server_socket, 10) < 0) {
        log_error(logger, "Error al escuchar en el socket");
        close(server_socket);
        return -1;
    }
    
    log_info(logger, "Servidor iniciado en puerto %s", port);
    return server_socket;
}

// Función para manejar una conexión de cliente en un hilo separado
void* handle_client_connection(void* args) {
    t_conexion_args* conexion_args = (t_conexion_args*)args;
    int client_socket = conexion_args->socket_conexion;
    t_log* logger = conexion_args->logger;
    
    log_info(logger, "Nuevo hilo creado para manejar conexión de cliente");
    
    // Procesar la conexión del cliente
    memory_process_connections(args);
    
    // Cerrar la conexión del cliente
    close(client_socket);
    log_info(logger, "Conexión de cliente cerrada");
    
    return NULL;
}

// Función principal del servidor multihilo
void run_multithreaded_server(memory_module_t* memory_module, t_log* logger) {
    g_memory_module = memory_module;
    g_logger = logger;
    
    // Inicializar el módulo de memoria global para el protocolo de comunicación
    init_memory_module_global(memory_module);
    
    // Crear socket servidor
    g_server_socket = create_server_socket(memory_module->config->PUERTO_ESCUCHA, logger);
    if (g_server_socket == -1) {
        log_error(logger, "Error al crear socket servidor");
        return;
    }
    
    log_info(logger, "Servidor multihilo iniciado. Esperando conexiones...");
    
    // Bucle principal del servidor
    while (g_server_running) {
        struct sockaddr_in client_addr;
        socklen_t client_addr_len = sizeof(client_addr);
        
        // Aceptar conexión de cliente
        int client_socket = accept(g_server_socket, (struct sockaddr*)&client_addr, &client_addr_len);
        if (client_socket < 0) {
            if (g_server_running) {
                log_error(logger, "Error al aceptar conexión de cliente");
            }
            continue;
        }
        
        log_info(logger, "Nueva conexión aceptada desde %s:%d", 
                inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
        
        // Crear argumentos para el hilo
        t_conexion_args* args = malloc(sizeof(t_conexion_args));
        if (args == NULL) {
            log_error(logger, "Error al alocar memoria para argumentos del hilo");
            close(client_socket);
            continue;
        }
        
        args->socket_conexion = client_socket;
        args->logger = logger;
        
        // Crear hilo para manejar la conexión
        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client_connection, args) != 0) {
            log_error(logger, "Error al crear hilo para cliente");
            free(args);
            close(client_socket);
            continue;
        }
        
        // Desacoplar el hilo para que se libere automáticamente
        pthread_detach(thread_id);
        
        log_info(logger, "Hilo creado para manejar conexión de cliente");
    }
    
    log_info(logger, "Servidor detenido");
}

int main(int argc, char *argv[])
{
    printf("Iniciando módulo de memoria...\n");
    // Verificar argumentos
    if (argc != 1) {
        fprintf(stderr, "Uso: %s\n", argv[0]);
        return EXIT_FAILURE;
    }
    
    // Crear logger
    t_log* logger = log_create("Memory.log", "Memory", 1, LOG_LEVEL_INFO);
    if (logger == NULL) {
        perror("Error al crear el logger");
        return EXIT_FAILURE;
    }
    
    log_info(logger, "Iniciando módulo de memoria...");
    
    // Cargar configuración
    t_memory_config* config = cargar_configuracion_memoria("../Configs/configs.config", logger);
    if (config == NULL) {
        log_error(logger, "Error al cargar la configuración. Finalizando Memoria.");
        log_destroy(logger);
        return EXIT_FAILURE;
    }
    
    // Establecer nivel de log según configuración
    log_destroy(logger);
    logger = log_create("Memory.log", "Memory", 1, log_level_from_string(config->LOG_LEVEL));
    
    log_info(logger, "Configuración cargada exitosamente");
    log_info(logger, "Puerto de escucha: %s", config->PUERTO_ESCUCHA);
    log_info(logger, "Tamaño de memoria: %s bytes", config->TAM_MEMORIA);
    log_info(logger, "Tamaño de página: %s bytes", config->TAM_PAGINA);
    log_info(logger, "Entradas por tabla: %s", config->ENTRADAS_POR_TABLA);
    log_info(logger, "Cantidad de niveles: %s", config->CANTIDAD_NIVELES);
    log_info(logger, "Retardo memoria: %s ms", config->RETARDO_MEMORIA);
    log_info(logger, "Path SWAP: %s", config->PATH_SWAPFILE);
    log_info(logger, "Retardo SWAP: %s ms", config->RETARDO_SWAP);
    log_info(logger, "Dump path: %s", config->DUMP_PATH);
    log_info(logger, "Path instrucciones: %s", config->PATH_INSTRUCCIONES);
    
    // Crear módulo de memoria
    memory_module_t* memory_module = create_memory_module("../Configs/configs.config", logger);
    if (memory_module == NULL) {
        log_error(logger, "Error al crear el módulo de memoria");
        destruir_configuracion_memoria(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }
    
    // Configurar manejo de señales
    setup_signal_handlers();
    
    log_info(logger, "Módulo de memoria creado exitosamente");
    log_info(logger, "Iniciando servidor multihilo...");
    
    // Ejecutar servidor multihilo
    run_multithreaded_server(memory_module, logger);
    
    // Limpieza final
    log_info(logger, "Finalizando módulo de memoria...");
    
    if (memory_module != NULL) {
        destroy_memory_module(memory_module);
    }
    
    if (config != NULL) {
        destruir_configuracion_memoria(config);
    }
    
    if (logger != NULL) {
        log_destroy(logger);
    }
    
    log_info(logger, "Módulo de memoria finalizado correctamente");
    return EXIT_SUCCESS;
}