#include "Include/Instrucitions_process/cycle_process.h"




void * inst_noop(t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: NOOP", process_context->PID);
    return NULL;
}

void *inst_write(int direccion, char* datos, t_cycle_process *process_context)
{
    uint32_t total_size = strlen(datos);
    uint32_t offset_datos = 0;

    // Log obligatorio Instrucción Ejecutada: “## PID: <PID> - Ejecutando: <INSTRUCCION> - <PARAMETROS>”
    log_info(process_context->logger, "## PID: %d - Ejecutando: WRITE - %d %s", process_context->PID, direccion, datos);

    while (total_size > 0) {
        uint32_t nro_pagina = calcular_nro_pagina(direccion);
        uint32_t desplazamiento = calcular_desplazamiento(direccion);
        uint32_t available_space = mem_params->page_size - desplazamiento;
        uint32_t to_write = total_size < available_space ? total_size : available_space;

        // Tomar el pedazo a escribir
        char* subdato = calloc(to_write + 1, 1);  // Asegura terminador nulo
        memcpy(subdato, datos + offset_datos, to_write);

        if (!cache_is_enabled()) {
            // Caché deshabilitada: escribir directamente en memoria
            uint32_t direccion_fisica = address_traductor(nro_pagina, desplazamiento, process_context);
            if (send_write_to_mem(process_context, direccion_fisica, to_write, subdato) == EXIT_FAILURE) {
                log_error(process_context->logger, "PID: %d - Error al escribir en memoria", process_context->PID);
                free(subdato);
                return NULL;
            }
            log_info(process_context->logger, "PID: %d - Accion: ESCRIBIR - Dirección física: %u - Valor: %s", process_context->PID, direccion_fisica, subdato);
        } else {
            // Caché habilitada
            void* contenido_pagina = cache_read(process_context->PID, nro_pagina);

            if (!contenido_pagina) {
                log_info(process_context->logger, "PID: %d - Cache Miss - Página: %u", process_context->PID, nro_pagina);
                uint32_t direccion_fisica = address_traductor(nro_pagina, 0, process_context);
                void* buffer_pagina = calloc(mem_params->page_size, 1); 

                if (serialize_read_page_from_mem(process_context, direccion_fisica, mem_params->page_size) == EXIT_FAILURE ||
                    receive_page_content(process_context, mem_params->page_size, buffer_pagina) == EXIT_FAILURE ||
                    cache_load_page(process_context->PID, nro_pagina, buffer_pagina, false, process_context) == EXIT_FAILURE) {
                    
                    log_error(process_context->logger, "PID: %d - Error al cargar página %u en caché", process_context->PID, nro_pagina);
                    free(buffer_pagina);
                    free(subdato);
                    return NULL;
                }

                free(buffer_pagina);
                contenido_pagina = cache_read(process_context->PID, nro_pagina);
            } else {
                log_info(process_context->logger, "PID: %d - Cache Hit - Página: %u", process_context->PID, nro_pagina);
            }

            memcpy(contenido_pagina + desplazamiento, subdato, to_write);
            cache_mark_modified(process_context->PID, nro_pagina);
            log_debug(process_context->logger, "PID: %d - Cache Write - Página: %u, Offset: %u, Datos: %s, content: %s", process_context->PID, nro_pagina, desplazamiento, subdato, contenido_pagina);
        
            for (int i = 0; i < 64; i++) {
                printf("%c", *((char*)contenido_pagina + i));
            }
            printf("\n");
        }

        // Avanzar
        direccion += to_write;
        offset_datos += to_write;
        total_size -= to_write;
        free(subdato);
    }

    return NULL;
}



void *inst_read(int direccion, int tamanio, t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: READ - %d %d", process_context->PID, direccion, tamanio);

    char *datos_leidos = calloc(tamanio + 1, 1);  // +1 para '\0'
    if (!datos_leidos) {
        log_error(process_context->logger, "PID: %d - Error al alocar buffer para lectura", process_context->PID);
        return NULL;
    }

    int offset_datos = 0;

    while (tamanio > 0) {
        uint32_t nro_pagina = calcular_nro_pagina(direccion);
        uint32_t desplazamiento = calcular_desplazamiento(direccion);
        uint32_t espacio_disponible = mem_params->page_size - desplazamiento;
        uint32_t a_leer = tamanio < espacio_disponible ? tamanio : espacio_disponible;

        if (cache_is_enabled()) {
            void* contenido_pagina = cache_read(process_context->PID, nro_pagina);

            if (!contenido_pagina) {
                log_info(process_context->logger, "PID: %d - Cache Miss - Página: %u", process_context->PID, nro_pagina);
                uint32_t direccion_fisica = address_traductor(nro_pagina, 0, process_context);
                void* buffer_pagina = calloc(mem_params->page_size, 1); 
                if (!buffer_pagina) {
                    log_error(process_context->logger, "PID: %d - Error al alocar buffer para leer página", process_context->PID);
                    free(datos_leidos);
                    return NULL;
                }

                if (serialize_read_page_from_mem(process_context, direccion_fisica, mem_params->page_size) == EXIT_FAILURE ||
                    receive_page_content(process_context, mem_params->page_size, buffer_pagina) == EXIT_FAILURE ||
                    cache_load_page(process_context->PID, nro_pagina, buffer_pagina, false, process_context) == EXIT_FAILURE) {
                    
                    log_error(process_context->logger, "PID: %d - Error al cargar página %u en caché", process_context->PID, nro_pagina);
                    free(buffer_pagina);
                    free(datos_leidos);
                    return NULL;
                }

                free(buffer_pagina);
                contenido_pagina = cache_read(process_context->PID, nro_pagina);
            } else {
                log_info(process_context->logger, "PID: %d - Cache Hit - Página: %u", process_context->PID, nro_pagina);
            }

            memcpy(datos_leidos + offset_datos, contenido_pagina + desplazamiento, a_leer);
        } else {
            uint32_t direccion_fisica = address_traductor(nro_pagina, desplazamiento, process_context);
            char* buffer = malloc(a_leer + 1);
            if (!buffer) {
                log_error(process_context->logger, "PID: %d - Error al alocar buffer para lectura directa", process_context->PID);
                free(datos_leidos);
                return NULL;
            }

            if (serialize_read_page_from_mem(process_context, direccion_fisica, a_leer) == EXIT_FAILURE ||
                receive_page_content(process_context, a_leer, buffer) == EXIT_FAILURE) {
                log_error(process_context->logger, "PID: %d - Error al leer desde Memoria", process_context->PID);
                free(buffer);
                free(datos_leidos);
                return NULL;
            }

            memcpy(datos_leidos + offset_datos, buffer, a_leer);
            log_info(process_context->logger, "PID: %d - Accion: LEER - Dirección física: %u - Valor: %s", process_context->PID, direccion_fisica, buffer);
            free(buffer);
        }

        direccion += a_leer;
        offset_datos += a_leer;
        tamanio -= a_leer;
    }

    log_debug(process_context->logger, "PID: %d - Resultado READ acumulado: %s", process_context->PID, datos_leidos);
    return datos_leidos;
}

void * inst_goto(int jump, t_cycle_process* process_context)
{
    process_context->PC = jump;
    
    log_info(process_context->logger, "## PID: %d - Ejecutando: GOTO - %d", process_context->PID, jump);

    return NULL;
}

void * inst_io(char * dipositivo,int tiempo, t_cycle_process *process_context) //Bloquea
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: IO - %s %d", process_context->PID, dipositivo, tiempo);
    //Limpio Entradas
    if (clear_process_entries(process_context) == EXIT_FAILURE)
    {
        log_error(process_context->logger, "Error al limpiar entradas de caché y TLB para el PID %d", process_context->PID);
        process_context->conection_failed = true;
        return NULL;
    }

    serialize_io_instruction(process_context, dipositivo, tiempo);
    
    return NULL;
}

void * inst_init_proc(char* path, int tamanio, t_cycle_process *process_context) //No bloquea
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: INIT_PROC - %s %d", process_context->PID, path, tamanio);
    serialize_init_proc(process_context->socket_dispatch, path, tamanio, process_context->logger); 
    return NULL;
}

void * inst_dump_memory(t_cycle_process *process_context) //Bloquea
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: DUMP_MEMORY", process_context->PID);
    //Limpio Entradas
    if (clear_process_entries(process_context) == EXIT_FAILURE)
    {
        log_error(process_context->logger, "Error al limpiar entradas de caché y TLB para el PID %d", process_context->PID);
        process_context->conection_failed = true;
        return NULL;
    }
    if (send_dump_memory(process_context) != EXIT_SUCCESS) {
        log_error(process_context->logger, "Error al enviar el dump de memoria");
        return NULL;
    }
    log_debug(process_context->logger, "Dump de memoria enviado correctamente");
    return NULL;
}

void * inst_exit(t_cycle_process *process_context) //Bloquea
{   
    log_info(process_context->logger, "## PID: %d - Ejecutando: EXIT", process_context->PID);
    //Limpio Entradas
    if (clear_process_entries(process_context) == EXIT_FAILURE)
    {
        log_error(process_context->logger, "Error al limpiar entradas de caché y TLB para el PID %d", process_context->PID);
        process_context->conection_failed = true;
        return NULL;
    }
    if(send_exit(process_context) != EXIT_SUCCESS) {
        log_error(process_context->logger, "Error al enviar la instrucción de salida");
        return NULL;
    }
    log_debug(process_context->logger, "Instrucción de salida enviada correctamente");
    process_context->process_returned = true; // Marcar el proceso como terminado
    return NULL;
}

// Limpia las entradas de caché y TLB para un proceso específico
int clear_process_entries(t_cycle_process *process_context) {
    if (cache_is_enabled()) {
        log_debug(process_context->logger, "PID: %d - Limpiando entradas de caché para el PID", process_context->PID);
        if (cache_clear_process(process_context->PID, process_context) == EXIT_FAILURE) {
            log_error(process_context->logger, "Error al limpiar la caché para el PID %d", process_context->PID);
            return EXIT_FAILURE;
        }
    }
    if (tlb_is_enabled()) {
        log_debug(process_context->logger, "PID: %d - Limpiando entradas de TLB para el PID", process_context->PID);
        tlb_clear_pid(process_context->PID);
    }
    log_debug(process_context->logger, "PID: %d - Entradas de caché y TLB limpiadas correctamente", process_context->PID);
    return EXIT_SUCCESS;
}
