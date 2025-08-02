#include "../Include/Communication/memoryCommunicationProtocol.h"
#include "../Include/Communication/memoryConnections.h"
#include "../Include/memory_structure.h"
#include "../Include/memory_instructions.h"
#include "../Include/memoriaMessageDeserialize.h"
#include <pthread.h>
#include <unistd.h>

// Variable global para el módulo de memoria
static memory_module_t* g_memory_module = NULL;

// Función para inicializar el módulo de memoria global
void init_memory_module_global(memory_module_t* memory_module) {
    g_memory_module = memory_module;
}

void memory_process_connections(void *args)
{
    t_conexion_args *conexion_args = (t_conexion_args *)args;
    t_log *logger = conexion_args->logger;
    int socket_conexion = conexion_args->socket_conexion;
    free(conexion_args);

    op_code_t op_code;
    t_memory_config* config = cargar_configuracion_memoria("../Configs/configs.config", logger);
    uint32_t retardo_memoria =  atoi(g_memory_module->config->RETARDO_MEMORIA);
    uint32_t retardo_swap =atoi(g_memory_module->config->RETARDO_SWAP) ;

    while (socket_conexion != -1)
    {
        // Log para diagnosticar qué datos se están recibiendo

        
        if (recv(socket_conexion, &op_code, sizeof(op_code_t), 0) == 0)
        {
            log_error(logger, "Error al recibir el mensaje del cliente, desconectando...");
            return;
        }

        // Log detallado del op_code recibido

        switch (op_code)
        {
        case INIT_PROC_MEM:
            handle_init_proc_mem(socket_conexion, logger);
            break;

        case KERNEL_MODULE:
            log_debug(logger, "## Kernel Conectado - FD del socket: %d", socket_conexion);
            break;

        case HANDSHAKEMEMORIA:
            break;

        case ASK_FOR_SPACE:
            handle_ask_for_space(socket_conexion, logger);
            break;

        case DUMP_MEMORY:
            handle_memory_dump(socket_conexion, logger);
            break;

        case EXIT_INSTRUCTION:
            handle_process_exit(socket_conexion, logger);
            break;

        case SUSP_PROCESS:
            handle_suspend_process(socket_conexion, logger,retardo_swap);
            break;

        case DES_SUSP_PROCESS:
            handle_desuspend_process(socket_conexion, logger,retardo_swap);
            break;

        case INST_REQUEST:
            handle_instruction_request(socket_conexion, logger,retardo_memoria);
            break;

        case READ:
            handle_read_memory(socket_conexion, logger);
            break;

        case WRITE:
            handle_write_memory(socket_conexion, logger);
            break;

        case MEM_PARAMETERS:
            handle_memory_parameters(socket_conexion, logger);
            break;

        case MMU_ADDRESS_TRANSLATION:
            handle_mmu_translation(socket_conexion, logger);
            break;

        default:
            break;
        }
    }
}

// ================= NUEVA LÓGICA PARA INIT_PROC_MEM =================
void handle_init_proc_mem(int socket_connection, t_log* logger) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        serialize_answer_space(false, socket_connection);
        return;
    }

    // Recibir stream_size
    uint32_t stream_size;
    if (recv(socket_connection, &stream_size, sizeof(uint32_t), 0) <= 0) {
        log_error(logger, "Error al recibir stream_size en INIT_PROC_MEM");
        serialize_answer_space(false, socket_connection);
        return;
    }

    // Recibir el stream completo
    void* stream = malloc(stream_size);
    if (recv(socket_connection, stream, stream_size, 0) <= 0) {
        log_error(logger, "Error al recibir stream en INIT_PROC_MEM");
        free(stream);
        serialize_answer_space(false, socket_connection);
        return;
    }

    // Deserializar los campos del stream
    uint32_t offset = 0;
    uint32_t pid;
    memcpy(&pid, stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    uint32_t path_size;
    memcpy(&path_size, stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);

    char* path = malloc(path_size);
    memcpy(path, stream + offset, path_size);
    offset += path_size;

    uint32_t process_size;
    memcpy(&process_size, stream + offset, sizeof(uint32_t));

    log_debug(logger, "[MEMORIA] INIT_PROC_MEM recibido: PID=%u, path=%s, size=%u", pid, path, process_size);

    // Inicializar el proceso
    uint32_t response = init_process(g_memory_module, pid, process_size, path, logger);
    if (response) {
        log_debug(logger, "[MEMORIA] Proceso %u inicializado exitosamente (INIT_PROC_MEM)", pid);
    } else {
        log_error(logger, "[MEMORIA] Error al inicializar proceso %u (INIT_PROC_MEM)", pid);
    }
    serialize_answer_space(response, socket_connection);

    // log obligatorio Creación de Proceso: “## PID: <PID> - Proceso Creado - Tamaño: <TAMAÑO>”
    
    log_info(logger, "## PID: %u - Proceso Creado - Tamaño: %u", pid, process_size);
    

    free(path);
    free(stream);
}

// Función para manejar solicitud de espacio
void handle_ask_for_space(int socket_connection, t_log* logger) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        serialize_answer_space(false, socket_connection);
        return;
    }

    // Recibir PID y TAMAÑO del proceso
    uint32_t pid, process_size;
    if (recv(socket_connection, &pid, sizeof(uint32_t), 0) <= 0 ||
        recv(socket_connection, &process_size, sizeof(uint32_t), 0) <= 0) {
        log_error(logger, "Error al recibir PID y process_size para ASK_FOR_SPACE");
        serialize_answer_space(false, socket_connection);
        return;
    }

    log_debug(logger, "[MEMORIA] Solicitud de admisión para PID %u con Tamaño %u (ASK_FOR_SPACE)", pid, process_size);

    // Verificar si hay espacio suficiente
    uint32_t page_size = atoi(g_memory_module->config->TAM_PAGINA);
    uint32_t required_frames = (process_size + page_size - 1) / page_size;
    uint32_t available_frames = get_available_frames_count(g_memory_module->real_memory);
    uint32_t response; 
    if((available_frames >= required_frames)){
        response=1;
    }
    else{
        response=0;
    }
    

    log_debug(logger, "[MEMORIA] ASK_FOR_SPACE: page_size=%u, required_frames=%u, available_frames=%u", 
             page_size, required_frames, available_frames);

    //usleep(*1000);
    serialize_answer_space(response, socket_connection);
    log_debug(logger, "[MEMORIA] Respuesta de espacio para PID %u enviada: %s", pid, response ? "ACEPTADO" : "RECHAZADO");
}

// Función para manejar memory dump
void handle_memory_dump(int socket_connection, t_log* logger) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        send_dump_response(socket_connection, false, logger);
        return;
    }

    // Recibir PID del proceso
    uint32_t pid;
    if (recv(socket_connection, &pid, sizeof(uint32_t), 0) <= 0) {
        log_error(logger, "Error al recibir PID para memory dump");
        send_dump_response(socket_connection, false, logger);
        return;
    }

    log_info(logger, "## PID: %u - Memory Dump solicitado", pid);
    
    bool success = create_memory_dump(g_memory_module, pid, logger);
    send_dump_response(socket_connection, success, logger);
}

// Función para manejar finalización de proceso
void handle_process_exit(int socket_connection, t_log* logger) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        send_exit_response(socket_connection, false, logger);
        return;
    }

    // Recibir PID del proceso
    uint32_t pid;
    if (recv(socket_connection, &pid, sizeof(uint32_t), 0) <= 0) {
        log_error(logger, "Error al recibir PID para finalización");
        send_exit_response(socket_connection, false, logger);
        return;
    }

    log_debug(logger, "[MEMORIA] Finalización solicitada para proceso %u", pid);
    
    bool success = finish_process(g_memory_module, pid, logger);
    send_exit_response(socket_connection, success, logger);
}

// Función para manejar suspensión de proceso
void handle_suspend_process(int socket_connection, t_log* logger,uint32_t retardo_swap) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        send_suspend_response(socket_connection, false, logger);
        return;
    }

    // Recibir PID del proceso
   uint32_t pid, process_size;
    if (recv(socket_connection, &pid, sizeof(uint32_t), 0) <= 0 ||
        recv(socket_connection, &process_size, sizeof(uint32_t), 0) <= 0) {
        log_error(logger, "Error al recibir PID y process_size para ASK_FOR_SPACE");
        return;
    }

    log_debug(logger, "[MEMORIA] Suspensión solicitada para proceso %u", pid);

    
    bool success = suspend_process(g_memory_module, pid, logger);
    //usleep(*1000);
    send_suspend_response(socket_connection, success, logger);
}

// Función para manejar des-suspensión de proceso
void handle_desuspend_process(int socket_connection, t_log* logger,uint32_t retardo_swap) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        send_desuspend_response(socket_connection, false, logger);
        return;
    }

    // Recibir PID del proceso
    uint32_t pid;
    if (recv(socket_connection, &pid, sizeof(uint32_t), 0) <= 0) {
        log_error(logger, "Error al recibir PID para des-suspensión");
        send_desuspend_response(socket_connection, false, logger);
        return;
    }

    log_debug(logger, "[MEMORIA] Des-suspensión solicitada para proceso %u", pid);

    
    bool success = desuspend_process(g_memory_module, pid, logger);
    usleep(1000*retardo_swap);

    send_desuspend_response(socket_connection, success, logger);
}

// Función para manejar solicitud de instrucción
void handle_instruction_request(int socket_connection, t_log* logger,uint32_t retardo_memoria) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        send_instruction_response(socket_connection, NULL, logger);
        return;
    }

    // Recibir PID y PC
    uint32_t pid, pc;
    if (deserialize_inst_request(socket_connection, &pid, &pc, logger) == EXIT_FAILURE) {
        log_error(logger, "Error al recibir PID y PC para solicitud de instrucción");
        send_instruction_response(socket_connection, NULL, logger);
        return;
    }

    log_debug(logger, "## PID: %u - Obtener instrucción: %u", pid, pc);
    
    Instruction instruction;
    bool success = get_instruction(g_memory_module, pid, pc, &instruction, logger);
    
    // log obligatorio Obtener instrucción: “## PID: <PID> - Obtener instrucción: <PC> - Instrucción: <INSTRUCCIÓN> <...ARGS>”
    if (success) {
        log_info(logger, "## PID: %u - Obtener instrucción: %u - Instrucción: %s %s %s", 
                 pid, pc, instruction.operation, instruction.operand1, instruction.operand2);
    } else {
        log_error(logger, "## PID: %u - Obtener instrucción: %u - Error al obtener la instrucción", pid, pc);
    }

    usleep(1000*retardo_memoria);

    if (success) {
        send_instruction_response(socket_connection, &instruction, logger);
    } else {
        send_instruction_response(socket_connection, NULL, logger);
    }
}

// Función para manejar lectura de memoria
// En: memoria/src/Communication/memoryCommunicationProtocol.c

void handle_read_memory(int socket_connection, t_log* logger) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        // Llama a la función de respuesta con un error, sin datos válidos
        send_read_response(socket_connection, NULL, 0, false, logger);
        return;
    }

    // Recibir PID, dirección virtual y tamaño
    uint32_t pid, address, size;
    if (deserialize_read_page_request(socket_connection, &pid, &address, &size, logger) == EXIT_FAILURE) {
        log_error(logger, "Error al recibir datos para lectura de memoria");
        send_read_response(socket_connection, NULL, 0, false, logger);
        return;
    }

    // **CORRECCIÓN 1: Alojar un búfer para la página completa**
    //uint32_t page_size = atoi(g_memory_module->config->TAM_PAGINA);
    void* page_buffer = malloc(size);
    if (page_buffer == NULL) {
        log_error(logger, "Error al alocar buffer para la página (PID: %u)", pid);
        send_read_response(socket_connection, NULL, 0, false, logger);
        return;
    }

    log_debug(logger, "## PID: %u - Solicitud de Lectura de Página - Dir. Virtual: %u", pid, address);
    
    // **CORRECCIÓN 2: Usar el nuevo búfer para leer la página**
    bool success = read_memory_address(g_memory_module, pid, address, size, page_buffer, logger);
    
    log_debug(logger, "## PID: %u - Lectura Exitosa - Dir. Física: %u - Tamaño: %u", pid, address, size);
    
    // **CORRECCIÓN 3: Enviar el búfer completo usando la función de respuesta adaptada**
    send_read_response(socket_connection, page_buffer, size, success, logger);

    // Log obligatorio Escritura / lectura en espacio de usuario: “## PID: <PID> - <Escritura/Lectura> - Dir. Física: <DIRECCIÓN_FÍSICA> - Tamaño: <TAMAÑO>”
    if (success) {
        log_info(logger, "## PID: %u - Lectura - Dir. Física: %u - Tamaño: %u", pid, address, size);
    } else {
        log_error(logger, "## PID: %u - Error al leer la memoria en Dir. Virtual: %u", pid, address);
    }

    // **CORRECCIÓN 4: Liberar la memoria del búfer**
    free(page_buffer);
}

// Función para manejar escritura de memoria
// En: memoria/src/Communication/memoryCommunicationProtocol.c

void handle_write_memory(int socket_connection, t_log* logger) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        send_write_response(socket_connection, false, logger);
        return;
    }

    uint32_t pid, virtual_address;
    uint32_t data_size; // Renombrado para mayor claridad
    char* data_buffer = NULL;

    if (deserialize_write(socket_connection, &pid, &virtual_address, &data_size, &data_buffer, logger) == EXIT_FAILURE) {
        log_error(logger, "Error al recibir los datos para la escritura en memoria");
        send_write_response(socket_connection, false, logger);
        if(data_buffer) free(data_buffer);
        return;
    }

    log_debug(logger, "## PID: %u - Solicitud de Escritura - Dir. Virtual: %u, Tamaño: %u", pid, virtual_address, data_size);

    uint32_t physical_address = virtual_address; 

    
    bool success = write_memory_buffer(g_memory_module->real_memory, physical_address, data_buffer, data_size, logger);
    if (success) {
    process_page_tables_t* process_tables = find_process_tables(g_memory_module, pid);
    if (process_tables) {
        // Obtenemos la entrada de la tabla de páginas para la dirección que acabamos de escribir.
        page_table_entry_t* entry = get_page_table_entry(process_tables, virtual_address, logger); 
        if (entry != NULL) {
            entry->dirty = true;
        }
    }
}

    
    send_write_response(socket_connection, success, logger);

    // Log obligatorio Escritura / lectura en espacio de usuario: “## PID: <PID> - <Escritura/Lectura> - Dir. Física: <DIRECCIÓN_FÍSICA> - Tamaño: <TAMAÑO>”
    if (success) {
        log_info(logger, "## PID: %u - Escritura - Dir. Física: %u - Tamaño: %u", pid, physical_address, data_size);
    } else {
        log_error(logger, "## PID: %u - Error al escribir en la memoria en Dir. Virtual: %u", pid, virtual_address);
    }

    
    free(data_buffer);
}

//Función para enviar parametros a CPU
void handle_memory_parameters(int socket_connection, t_log* logger) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        return;
    }
    // Serializar los parámetros de memoria
    send_memory_parameters(socket_connection, g_memory_module, logger);
}

// Función para manejar la traduccion de direcciones
void handle_mmu_translation(int socket_connection, t_log* logger) {
    if (g_memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        uint32_t marco_invalido = UINT32_MAX;
        send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
        return;
    }

    t_mmu_request* request = deserialize_mmu_request(socket_connection, logger, g_memory_module);
    if (!request) {
        log_error(logger, "Error al deserializar request de MMU");
        uint32_t marco_invalido = UINT32_MAX;
        send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
        return;
    }

    send_mmu_translation(socket_connection, request, logger);

    free(request->entries);
    free(request);
}



// Funciones auxiliares para enviar respuestas

void send_dump_response(int socket_connection, bool success, t_log* logger) {
    op_code_t response_code = success ? SYS_DUMP_MEMORY_OK : SYS_DUMP_MEMORY_BAD;
    send(socket_connection, &response_code, sizeof(op_code_t), 0);
    log_debug(logger, "[MEMORIA] Respuesta de memory dump enviada: %s", success ? "OK" : "ERROR");
}

void send_exit_response(int socket_connection, bool success, t_log* logger) {
    uint32_t response_code = MEMORY_ENDED_PROCESS;
    send(socket_connection, &response_code, sizeof(uint32_t), 0);
    
    uint32_t success_uint = success ? 1 : 0;
    send(socket_connection, &success_uint, sizeof(uint32_t), 0);
    log_debug(logger, "[MEMORIA] Respuesta de finalización enviada: %s", success ? "OK" : "ERROR");
}

void send_suspend_response(int socket_connection, bool success, t_log* logger) {
    uint32_t response_code = success ? 1 : 0;
    send(socket_connection, &response_code, sizeof(uint32_t), 0);
    log_debug(logger, "[MEMORIA] Respuesta de suspensión enviada: %s", success ? "OK" : "ERROR");
}

void send_desuspend_response(int socket_connection, bool success, t_log* logger) {
    uint32_t response_code = success ? 1 : 0;
    send(socket_connection, &response_code, sizeof(uint32_t), 0);
    log_debug(logger, "[MEMORIA] Respuesta de des-suspensión enviada: %s", success ? "OK" : "ERROR");
}

void send_instruction_response(int socket_connection, Instruction* instruction, t_log* logger) {
    if (instruction == NULL) {
        op_code_t response_code = SYS_DUMP_MEMORY_BAD;
        send(socket_connection, &response_code, sizeof(op_code_t), 0);
        log_debug(logger, "[MEMORIA] Respuesta de instrucción enviada: ERROR");
        return;
    }

    // ------------------ RESOLVER ESTA ASOCIACION ------------------ //

    op_code_t op;
    if (strcmp(instruction->operation, "NOOP") == 0) op = NOOP;
    else if (strcmp(instruction->operation, "READ") == 0) op = READ;
    else if (strcmp(instruction->operation, "WRITE") == 0) op = WRITE;
    else if (strcmp(instruction->operation, "GOTO") == 0) op = GOTO;
    else if (strcmp(instruction->operation, "IO") == 0) op = IO_INSTRUCTION;
    else if (strcmp(instruction->operation, "INIT_PROC") == 0) op = INIT_PROC;
    else if (strcmp(instruction->operation, "DUMP_MEMORY") == 0) op = DUMP_MEMORY;
    else if (strcmp(instruction->operation, "EXIT") == 0) op = EXIT_INSTRUCTION;
    else op = SYS_DUMP_MEMORY_BAD;

    // ------------------ RESOLVER ESTA ASOCIACION ------------------ //

    if (serialize_instruction(socket_connection, instruction, op, logger) == EXIT_SUCCESS) {
        log_debug(logger, "[MEMORIA] Instrucción enviada correctamente: %s", instruction->operation);
    } else {
        log_error(logger, "[MEMORIA] Fallo al enviar instrucción");
    }
}


void send_read_response(int socket_connection, void* data, uint32_t size, bool success, t_log* logger) {
    op_code_t response_code = success ? PAGE_CONTENT : SEND_BAD;
    
    // 1. Enviar el op_code (éxito o error)
    send(socket_connection, &response_code, sizeof(op_code_t), 0);
    
    // 2. Si la operación fue exitosa, enviar los datos de la página
    if (success) {
        // Enviar el contenido de la página
        send(socket_connection, data, size, 0);
    }

    // 3. Registrar el resultado en el log
    if(success) {
        log_debug(logger, "[MEMORIA] Respuesta de lectura de página enviada: OK (Tamaño=%u)", size);
    } else {
        log_error(logger, "[MEMORIA] Respuesta de lectura de página enviada: ERROR");
    }
}

void send_write_response(int socket_connection, bool success, t_log* logger) {
    op_code_t response_code = success ? WRITE_OK : SEND_BAD;
    send(socket_connection, &response_code, sizeof(op_code_t), 0);
    log_debug(logger, "[MEMORIA] Respuesta de escritura enviada: %s", success ? "OK" : "ERROR");
}

void send_memory_parameters(int socket_connection, memory_module_t* memory_module, t_log* logger) {
    if (memory_module == NULL) {
        log_error(logger, "Módulo de memoria no inicializado");
        return;
    }
    if (serialize_memory_parameters(socket_connection, memory_module) == EXIT_FAILURE) {
        log_error(logger, "Error al serializar los parámetros de memoria");
        return;
    }
    log_debug(logger, "[MEMORIA] Parámetros enviados a la CPU: Tamaño de página: %s, Entradas por tabla: %s, Niveles de tablas: %s", 
             memory_module->config->TAM_PAGINA, memory_module->config->ENTRADAS_POR_TABLA, memory_module->config->CANTIDAD_NIVELES);
}

void send_mmu_translation(int socket_connection, t_mmu_request* request, t_log* logger) {
    process_page_tables_t* tablas = find_process_tables(g_memory_module, request->pid);
    if (!tablas) {
        log_error(logger, "PID %d no encontrado en tablas", request->pid);
        uint32_t marco_invalido = UINT32_MAX;
        send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
        return;
    }

    page_table_t* tabla_actual = tablas->root_table;
    page_table_entry_t* entrada = NULL;

    for (uint32_t i = 0; i < request->levels; i++) {
        uint32_t entrada_idx = request->entries[i];
        log_debug(logger, "PID: %u - Nivel %u - Entrada %u", request->pid, i, entrada_idx);

        if (entrada_idx >= tabla_actual->entry_count) {
            log_error(logger, "Entrada %u inválida en nivel %u", entrada_idx, i);
            uint32_t marco_invalido = UINT32_MAX;
            send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
            return;
        }

        if (i < request->levels - 1) {
            if (tabla_actual->subtables == NULL || tabla_actual->subtables[entrada_idx] == NULL) {
                log_error(logger, "Subtabla faltante en nivel %u, entrada %u", i, entrada_idx);
                uint32_t marco_invalido = UINT32_MAX;
                send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
                return;
            }
            tabla_actual = tabla_actual->subtables[entrada_idx];
        } else {
            entrada = &tabla_actual->entries[entrada_idx];
        }
    }

    if (!entrada) {
        log_error(logger, "Entrada final no encontrada");
        uint32_t marco_invalido = UINT32_MAX;
        send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
        return;
    }

    if (!entrada->present) {
        log_debug(logger, "PID %u - Página no presente. Intentando traer desde SWAP...", request->pid);

        uint32_t swap_offset = entrada->frame_number; // Se guardó en swap_out
        uint32_t page_size = g_memory_module->real_memory->page_size;

        uint32_t marco = find_free_frame(g_memory_module->real_memory);
        if (marco == UINT32_MAX) {
            log_error(logger, "No hay marcos libres para traer página desde SWAP");
            uint32_t marco_invalido = UINT32_MAX;
            send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
            return;
        }
        allocate_frame(g_memory_module->real_memory, marco);

        void* buffer = malloc(page_size);
        if (!buffer) {
            log_error(logger, "Fallo al reservar buffer para SWAP");
            free_frame(g_memory_module->real_memory, marco);
            uint32_t marco_invalido = UINT32_MAX;
            send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
            return;
        }

        uint32_t numero_pagina_virtual = 0;
            for (uint32_t i = 0; i < request->levels; i++) {
                numero_pagina_virtual *= atoi(g_memory_module->config->ENTRADAS_POR_TABLA);
                numero_pagina_virtual += request->entries[i];
            }

        if (!read_page_from_swap(g_memory_module->swap_memory, request->pid, numero_pagina_virtual, buffer, page_size, atoi(g_memory_module->config->RETARDO_SWAP), logger)) {
            log_error(logger, "Fallo lectura de página desde SWAP para PID %u - Página Virtual %u", request->pid, numero_pagina_virtual);
            free(buffer);
            free_frame(g_memory_module->real_memory, marco);
            uint32_t marco_invalido = UINT32_MAX;
            send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
            return;
        }

        write_memory_page(g_memory_module->real_memory, marco, buffer, logger);
        free(buffer);

        if (!write_memory_page(g_memory_module->real_memory, marco, buffer, logger)) {
            log_error(logger, "Fallo escritura de página desde SWAP a marco %u", marco);
            free_frame(g_memory_module->real_memory, marco);
            uint32_t marco_invalido = UINT32_MAX;
            send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
            return;
        }

        entrada->frame_number = marco;
        entrada->present = true;
        entrada->dirty = false;

        log_debug(logger, "Página cargada desde SWAP al marco %u (PID %u)", marco, request->pid);
    }

    uint32_t marco = entrada->frame_number;

    // Calcular número de página para log
    uint32_t numero_pagina = 0;
    for (uint32_t i = 0; i < request->levels; i++) {
        numero_pagina *= atoi(g_memory_module->config->ENTRADAS_POR_TABLA);
        numero_pagina += request->entries[i];
    }

    log_debug(logger, "PID: %u - OBTENER MARCO - Página: %u - Marco: %u", request->pid, numero_pagina, marco);
    log_debug(logger, "PID: %u - *** MARCO (send_mmu) ***: %u", request->pid, marco);
    send(socket_connection, &marco, sizeof(uint32_t), 0);
}



// void send_mmu_translation(int socket_connection, t_mmu_request* request, t_log* logger) {
//     process_page_tables_t* tablas = find_process_tables(g_memory_module, request->pid);
//     if (!tablas) {
//         log_error(logger, "PID %d no encontrado en tablas", request->pid);
//         uint32_t marco_invalido = UINT32_MAX;
//         send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
//         return;
//     }
//     page_table_t* tabla_actual = tablas->root_table;
//     page_table_entry_t* entrada = NULL;
//     for (uint32_t i = 0; i < request->levels; i++) {
//         uint32_t entrada_idx = request->entries[i];
//         if (entrada_idx >= tabla_actual->entry_count) {
//             log_error(logger, "Entrada %u inválida en nivel %u", entrada_idx, i);
//             uint32_t marco_invalido = UINT32_MAX;
//             send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
//             return;
//         }
//         entrada = &tabla_actual->entries[entrada_idx];
//         if (!entrada->present) {
//             log_error(logger, "Entrada %u del nivel %u no está presente", entrada_idx, i);
//             uint32_t marco_invalido = UINT32_MAX;
//             send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
//             return;
//         }
//         if (i < request->levels - 1) {
//             if (tabla_actual->subtables == NULL || tabla_actual->subtables[entrada_idx] == NULL) {
//                 log_error(logger, "Subtabla faltante en nivel %u, entrada %u", i, entrada_idx);
//                 uint32_t marco_invalido = UINT32_MAX;
//                 send(socket_connection, &marco_invalido, sizeof(uint32_t), 0);
//                 return;
//             }
//             tabla_actual = tabla_actual->subtables[entrada_idx];
//         }
//     }
//     uint32_t marco = entrada->frame_number;
//     log_debug(logger, "PID: %u - *** MARCO (send_mmu) ***: %u", marco);
//     log_info(logger, "Traducción completa - PID: %u - Marco: %u", request->pid, marco);
//     send(socket_connection, &marco, sizeof(uint32_t), 0);
// }