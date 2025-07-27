#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <sys/socket.h>
#include "Include/memory_config.h"
#include "../../utils/src/utils/utils.h"
#include "Include/memoriaMessageDeserialize.h"


// Deserializa la petición del kernel solicitando espacio
uint32_t deserialize_ask_for_space(int socket_connection, op_code_t* received_op_code) {
    uint32_t process_size;
    
    // Debug: mostrar qué estamos esperando recibir
    printf("[MEMORIA] Memoria deserializando ASK_FOR_SPACE\n");
    
    // El op_code ya fue leído en el bucle principal, solo necesitamos leer:
    // [stream_size: uint32_t] + [stream: uint32_t]
    uint32_t stream_size;
    
    // Recibir el tamaño del stream
    if (recv(socket_connection, &stream_size, sizeof(uint32_t), 0) <= 0) {
        printf("[MEMORIA] Memoria error al recibir stream_size\n");
        return 0;
    }

    printf("[MEMORIA] Memoria recibió stream_size: %u\n", stream_size);

    // Recibir el contenido del stream
    void* stream = malloc(stream_size);
    if (recv(socket_connection, stream, stream_size, 0) <= 0) {
        printf("[MEMORIA] Memoria error al recibir stream\n");
        free(stream);
        return 0;
    }

    // Extraer process_size del stream recibido
    memcpy(&process_size, stream, sizeof(uint32_t));

    printf("[MEMORIA] Memoria extrajo process_size: %u\n", process_size);

    // Liberar memoria reservada
    free(stream);
    
    stream = NULL;
    printf("[MEMORIA] El tamano del proceso es: %u\n", process_size);
    return process_size;
}

// Deserializa una solicitud de instrucción enviada por la CPU: [PID][PC]
int deserialize_inst_request(int socket_cpu, uint32_t* pid, uint32_t* pc, t_log* logger) {

    uint32_t stream_size;
    ssize_t bytes = recv(socket_cpu, &stream_size, sizeof(uint32_t), 0);
    if (bytes <= 0 || stream_size != sizeof(uint32_t) * 2) {
        log_error(logger, "Error al recibir stream_size o tamaño inesperado");
        return EXIT_FAILURE;
    }

    uint8_t buffer[sizeof(uint32_t)*2];
    bytes = recv(socket_cpu, buffer, stream_size, 0);
    if (bytes <= 0) {
        log_error(logger, "Error al recibir stream de la instrucción o conexión cerrada");
        return EXIT_FAILURE;
    }

    memcpy(pid, buffer, sizeof(uint32_t));
    memcpy(pc, buffer + sizeof(uint32_t), sizeof(uint32_t));

    log_debug(logger, "INST_REQUEST deserializado: PID=%u, PC=%u", *pid, *pc);

    return EXIT_SUCCESS;
}

int deserialize_read_page_request(int socket_connection, uint32_t* pid, uint32_t* page_number, uint32_t* page_size, t_log* logger) {
    uint32_t stream_size;
    void* stream;

    // Recibir el tamaño del stream
    if (recv(socket_connection, &stream_size, sizeof(uint32_t), MSG_WAITALL) <= 0) {
        log_error(logger, "Error al recibir stream_size en READ_PAGE_REQUEST");
        return EXIT_FAILURE;
    }

    // Recibir el stream
    stream = malloc(stream_size);
    if (!stream) {
        log_error(logger, "Error al alocar memoria para el stream en READ_PAGE_REQUEST");
        return EXIT_FAILURE;
    }

    if (recv(socket_connection, stream, stream_size, MSG_WAITALL) <= 0) {
        log_error(logger, "Error al recibir el stream en READ_PAGE_REQUEST");
        free(stream);
        return EXIT_FAILURE;
    }

    // Deserializar PID, page_number y page_size
    uint32_t offset = 0;
    memcpy(pid, stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(page_number, stream + offset, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(page_size, stream + offset, sizeof(uint32_t));

    log_debug(logger, "READ_PAGE_REQUEST deserializado: PID=%d, page_number=%d, page_size=%d", *pid, *page_number, *page_size);

    free(stream);
    return EXIT_SUCCESS;
}

int serialize_memory_parameters(int socket_connection, memory_module_t* memory_module) {
    // Serializar los parámetros de memoria
    uint32_t page_size = atoi(memory_module->config->TAM_PAGINA);
    uint32_t entries_per_table = atoi(memory_module->config->ENTRADAS_POR_TABLA);
    uint32_t levels = atoi(memory_module->config->CANTIDAD_NIVELES);

    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete) return EXIT_FAILURE;

    paquete->op_code = MEM_PARAMETERS;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer) { free(paquete); return EXIT_FAILURE; }

    // Serializar los parámetros
    paquete->buffer->stream_size = sizeof(uint32_t) * 3; // page_size, swap_size, levels
    paquete->buffer->stream = malloc(paquete->buffer->stream_size);
    if (!paquete->buffer->stream) { free(paquete->buffer); free(paquete); return EXIT_FAILURE; }
    uint32_t offset = 0;
    memcpy(paquete->buffer->stream + offset, &page_size, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, &entries_per_table, sizeof(uint32_t));
    offset += sizeof(uint32_t);
    memcpy(paquete->buffer->stream + offset, &levels, sizeof(uint32_t));

    // Enviar op_code
    if (send(socket_connection, &(paquete->op_code), sizeof(op_code_t), 0) == -1) {
        free(paquete->buffer->stream); free(paquete->buffer); free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar tamaño del stream
    if (send(socket_connection, &(paquete->buffer->stream_size), sizeof(uint32_t), 0) == -1) {
        free(paquete->buffer->stream); free(paquete->buffer); free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar stream
    if (send(socket_connection, paquete->buffer->stream, paquete->buffer->stream_size, 0) == -1) {
        free(paquete->buffer->stream); free(paquete->buffer); free(paquete);
        return EXIT_FAILURE;
    }

    free(paquete->buffer->stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
    
}

// Serializa y envía la respuesta al kernel
void serialize_answer_space(uint32_t answer, int socket_connection) {
    
    printf("[DEBUG] Memoria enviando respuesta: answer=%i\n" 
           , answer);
    // Enviar bool directamente (formato que espera el kernel)
    send(socket_connection, &answer, sizeof(uint32_t), 0);
   

}

t_mmu_request* deserialize_mmu_request(int socket, t_log* logger, memory_module_t* g_memory_module) {
    t_mmu_request* req = malloc(sizeof(t_mmu_request));
    if (!req) {
        log_error(logger, "No se pudo reservar memoria para t_mmu_request");
        return NULL;
    }

    req->levels = atoi(g_memory_module->config->CANTIDAD_NIVELES);

    // Recibir el tamaño del stream
    uint32_t stream_size = 0;
    ssize_t bytes = recv(socket, &stream_size, sizeof(uint32_t), MSG_WAITALL);
    if (bytes != sizeof(uint32_t)) {
        log_error(logger, "Error al recibir stream_size de MMU request");
        free(req);
        return NULL;
    }

    // Validar que el tamaño recibido sea el esperado
    size_t expected_size = sizeof(uint32_t) + sizeof(uint32_t) * req->levels;
    if (stream_size != expected_size) {
        log_error(logger, "Tamaño de stream inesperado: recibido %u, esperado %zu", stream_size, expected_size);
        free(req);
        return NULL;
    }

    // Recibir el paquete completo: [PID][entries...]
    uint8_t* buffer = malloc(stream_size);
    if (!buffer) {
        log_error(logger, "No se pudo reservar memoria para el buffer de MMU");
        free(req);
        return NULL;
    }
    bytes = recv(socket, buffer, stream_size, MSG_WAITALL);
    if (bytes != stream_size) {
        log_error(logger, "Error al recibir el paquete MMU: esperado %u bytes, recibido %zd", stream_size, bytes);
        free(buffer);
        free(req);
        return NULL;
    }

    memcpy(&req->pid, buffer, sizeof(uint32_t));
    req->entries = malloc(sizeof(uint32_t) * req->levels);
    if (!req->entries) {
        log_error(logger, "No se pudo reservar memoria para entries de MMU");
        free(buffer);
        free(req);
        return NULL;
    }
    memcpy(req->entries, buffer + sizeof(uint32_t), sizeof(uint32_t) * req->levels);

    free(buffer);

    log_info(logger, "Deserializado request de traducción - PID: %u - Niveles: %u", req->pid, req->levels);
    return req;
}


// Serializa y envía una instrucción a la CPU según el op_code y el contenido de Instruction
int serialize_instruction(int socket_connection, Instruction* instruction, op_code_t op_code, t_log* logger) {
    t_paquete *paquete = malloc(sizeof(t_paquete));
    if (!paquete) return EXIT_FAILURE;

    paquete->op_code = op_code;
    paquete->buffer = malloc(sizeof(t_buffer_V2));
    if (!paquete->buffer) { free(paquete); return EXIT_FAILURE; }

    uint32_t stream_size = 0;
    void* stream = NULL;

    switch (op_code) {
        case NOOP:
            // No hay datos adicionales
            stream_size = 0;
            stream = NULL;
            break;

        case DUMP_MEMORY:
            // No hay datos adicionales
            stream_size = 0;
            stream = NULL;
            break;

        case EXIT_INSTRUCTION:
            // No hay datos adicionales
            stream_size = 0;
            stream = NULL;
            break;

        case WRITE: {
            // [direccion][tamaño][datos]
            uint32_t address = atoi(instruction->operand1);
            uint32_t data_size = strlen(instruction->operand2) + 1;
            stream_size = sizeof(uint32_t) * 2 + data_size;
            stream = malloc(stream_size);
            memcpy(stream, &address, sizeof(uint32_t));
            memcpy(stream + sizeof(uint32_t), &data_size, sizeof(uint32_t));
            memcpy(stream + 2 * sizeof(uint32_t), instruction->operand2, data_size);
            break;
        }

        case READ: {
            // [direccion][tamaño]
            uint32_t address = instruction->operand1;
            uint32_t size = atoi(instruction->operand2);
            stream_size = sizeof(uint32_t) * 2;
            stream = malloc(stream_size);
            memcpy(stream, &address, sizeof(uint32_t));
            memcpy(stream + sizeof(uint32_t), &size, sizeof(uint32_t));
            break;
        }

        case GOTO: {
            // [PC]
            uint32_t goto_PC = atoi(instruction->operand1);
            stream_size = sizeof(uint32_t);
            stream = malloc(stream_size);
            memcpy(stream, &goto_PC, sizeof(uint32_t));
            break;
        }

        case IO_INSTRUCTION: {
            // [device_size][device][time]
            uint32_t device_size = strlen(instruction->operand1) + 1;
            uint32_t time = atoi(instruction->operand2);
            stream_size = sizeof(uint32_t) + device_size + sizeof(uint32_t);
            stream = malloc(stream_size);
            memcpy(stream, &device_size, sizeof(uint32_t));
            memcpy(stream + sizeof(uint32_t), instruction->operand1, device_size);
            memcpy(stream + sizeof(uint32_t) + device_size, &time, sizeof(uint32_t));
            break;
        }

        case INIT_PROC: {
            // [path_size][path][file_size]
            uint32_t path_size = strlen(instruction->operand1) + 1;
            uint32_t file_size = atoi(instruction->operand2);
            stream_size = sizeof(uint32_t) + path_size + sizeof(uint32_t);
            stream = malloc(stream_size);
            memcpy(stream, &path_size, sizeof(uint32_t));
            memcpy(stream + sizeof(uint32_t), instruction->operand1, path_size);
            memcpy(stream + sizeof(uint32_t) + path_size, &file_size, sizeof(uint32_t));
            break;
        }

        default:
            log_error(logger, "serialize_instruction: op_code no soportado: %d", op_code);
            free(paquete->buffer); free(paquete);
            return EXIT_FAILURE;
    }

    paquete->buffer->stream_size = stream_size;
    paquete->buffer->stream = stream;

    // Enviar op_code
    if (send(socket_connection, &paquete->op_code, sizeof(op_code_t), 0) <= 0) {
        free(stream); free(paquete->buffer); free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar tamaño del stream
    if (send(socket_connection, &paquete->buffer->stream_size, sizeof(uint32_t), 0) <= 0) {
        free(stream); free(paquete->buffer); free(paquete);
        return EXIT_FAILURE;
    }
    // Enviar stream
    if (stream_size > 0) {
        if (send(socket_connection, paquete->buffer->stream, paquete->buffer->stream_size, 0) <= 0) {
            free(stream); free(paquete->buffer); free(paquete);
            return EXIT_FAILURE;
        }
    }

    free(stream);
    free(paquete->buffer);
    free(paquete);

    return EXIT_SUCCESS;
}

int deserialize_write(int socket_connection, uint32_t** PID, uint32_t** address, uint32_t** data_size, char** data, t_log * logger) {
    uint32_t stream_size;
    ssize_t bytes = recv(socket_connection, &stream_size, sizeof(uint32_t), MSG_WAITALL);
    if (bytes <= 0 || stream_size < sizeof(uint32_t) * 3) {
        log_error(logger, "Error al recibir stream_size o tamaño inesperado");
        return EXIT_FAILURE;
    }

    uint8_t* buffer = malloc(stream_size);
    if (!buffer) {
        log_error(logger, "No se pudo reservar memoria para el buffer de WRITE");
        return EXIT_FAILURE;
    }

    bytes = recv(socket_connection, buffer, stream_size, MSG_WAITALL);
    if (bytes <= 0) {
        log_error(logger, "Error al recibir el stream de WRITE o conexión cerrada");
        free(buffer);
        return EXIT_FAILURE;
    }

    // Reservar memoria para los campos individuales
    *PID = malloc(sizeof(uint32_t));
    *address = malloc(sizeof(uint32_t));
    *data_size = malloc(sizeof(uint32_t));
    
    if (!(*PID) || !(*address) || !(*data_size)) {
        log_error(logger, "No se pudo reservar memoria para PID, address o data_size");
        free(buffer);
        if (*PID) free(*PID);
        if (*address) free(*address);
        if (*data_size) free(*data_size);
        return EXIT_FAILURE;
    }

    // Copiar campos
    memcpy(*PID, buffer, sizeof(uint32_t));
    memcpy(*address, buffer + sizeof(uint32_t), sizeof(uint32_t));
    memcpy(*data_size, buffer + sizeof(uint32_t) * 2, sizeof(uint32_t));

    // Verificación de overflow
    if (stream_size < sizeof(uint32_t) * 3 + **data_size) {
        log_error(logger, "Tamaño de stream no coincide con tamaño de datos");
        free(buffer);
        free(*PID); free(*address); free(*data_size);
        return EXIT_FAILURE;
    }

    // Reservar y copiar los datos
    *data = malloc(**data_size + 1); // +1 para '\0'
    if (!(*data)) {
        log_error(logger, "No se pudo reservar memoria para los datos de WRITE");
        free(buffer);
        free(*PID); free(*address); free(*data_size);
        return EXIT_FAILURE;
    }

    memcpy(*data, buffer + sizeof(uint32_t) * 3, **data_size);
    (*data)[**data_size] = '\0'; // Terminador nulo seguro

    free(buffer);

    log_debug(logger, "WRITE deserializado: PID=%u, Address=%u, DataSize=%u, Data=%s", **PID, **address, **data_size, *data);
    
    return EXIT_SUCCESS;
}
