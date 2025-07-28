#include "Include/Instrucitions_process/cycle_process.h"




void * inst_noop(t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: NOOP", process_context->PID);
    return NULL;
}

void * inst_write(int direccion, char* datos, t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: WRITE - %d %s", process_context->PID, direccion, datos);

    uint32_t nro_pagina = calcular_nro_pagina(direccion);
    uint32_t desplazamiento = calcular_desplazamiento(direccion);
    uint32_t tamanio = strlen(datos);

    // --- Si la caché está deshabilitada: escribir directamente en memoria ---
    if (!cache_is_enabled()) {
        uint32_t direccion_fisica = address_traductor(nro_pagina, desplazamiento, process_context);

        if (send_write_to_mem(process_context, direccion_fisica, tamanio, datos) == EXIT_FAILURE) {
            log_error(process_context->logger, "PID: %d - Error al escribir en memoria", process_context->PID);
            return NULL;
        }
        // Log obligatorio Lectura/Escritura Memoria: “PID: <PID> - Acción: <LEER / ESCRIBIR> - Dirección Física: <DIRECCION_FISICA> - Valor: <VALOR LEIDO / ESCRITO>”.
        log_info(process_context->logger, "PID: %d - Accion: ESCRIBIR - Dirección física: %u - Valor: %s", process_context->PID, direccion_fisica, datos);
        return NULL;
    }

    // --- Si la caché está habilitada ---
    void* contenido_pagina = cache_read(process_context->PID, nro_pagina);

    if (contenido_pagina != NULL) {
        // Log Obligatorio Página encontrada en Caché: “PID: <PID> - Cache Hit - Pagina: <NUMERO_PAGINA>”
        log_info(process_context->logger, "PID: %d - Cache Hit - Página: %u", process_context->PID, nro_pagina);
        memcpy(contenido_pagina + desplazamiento, datos, tamanio);
        cache_mark_modified(process_context->PID, nro_pagina);
        log_debug(process_context->logger, "PID: %d - Cache Write - Página: %u, Datos: %s", process_context->PID, nro_pagina, datos);
        return NULL;
    }

    // Log obligatorio Página faltante en Caché: “PID: <PID> - Cache Miss - Pagina: <NUMERO_PAGINA>”
    log_info(process_context->logger, "PID: %d - Cache Miss - Página: %u", process_context->PID, nro_pagina);
    uint32_t direccion_fisica = address_traductor(nro_pagina, desplazamiento, process_context);
    uint32_t marco = direccion_fisica - desplazamiento;

    void* buffer_pagina = malloc(mem_params->page_size);
    if (!buffer_pagina) {
        log_error(process_context->logger, "PID: %d - Error al alocar memoria para leer página", process_context->PID);
        return NULL;
    }

    if (serialize_read_page_from_mem(process_context, marco, mem_params->page_size) == EXIT_FAILURE) {
        log_error(process_context->logger, "PID: %d - Error al leer página completa desde Memoria", process_context->PID);
        free(buffer_pagina);
        return NULL;
    }
    //Recibir pagina solicitada
    if(receive_page_content(process_context, mem_params->page_size, buffer_pagina) == EXIT_FAILURE) {
        log_error(process_context->logger, "PID: %d - Error al recibir página desde Memoria", process_context->PID);
        free(buffer_pagina);
        return NULL;
    }
    // Cargar en caché y luego escribir sobre esa copia
    if(cache_load_page(process_context->PID, nro_pagina, buffer_pagina, false, process_context) == EXIT_FAILURE) {
        log_error(process_context->logger, "PID: %d - Error al cargar página en caché", process_context->PID);
        free(buffer_pagina);
        return NULL;
    }

    void* pagina_en_cache = cache_read(process_context->PID, nro_pagina);
    if (!pagina_en_cache) {
        log_error(process_context->logger, "PID: %d - Error al acceder a la página recién cargada en caché", process_context->PID);
        free(buffer_pagina);
        return NULL;
    }

    memcpy(pagina_en_cache + desplazamiento, datos, tamanio);
    cache_mark_modified(process_context->PID, nro_pagina);
    log_debug(process_context->logger, "PID: %d - Cache Write - Página: %u, Datos: %s", process_context->PID, nro_pagina, datos);

    free(buffer_pagina);
    return NULL;
}


void * inst_read(int direccion,int tamanio ,t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: READ - %d %d", process_context->PID, direccion, tamanio);
    uint32_t nro_pagina = calcular_nro_pagina(direccion);
    uint32_t desplazamiento = calcular_desplazamiento(direccion);
    
    if (cache_is_enabled()) {
        // Si la caché está habilitada
        void* contenido_pagina = cache_read(process_context->PID, nro_pagina);
        
        if (contenido_pagina != NULL) {
            // HIT de caché
            log_info(process_context->logger, "PID: %d - Cache Hit - Página: %u", process_context->PID, nro_pagina);
            void* datos_leidos = malloc(tamanio);
            memcpy(datos_leidos, contenido_pagina + desplazamiento, tamanio);
            log_debug(process_context->logger, "PID: %d - Cache Read - Página: %u, Datos: %s", process_context->PID, nro_pagina, (char*)datos_leidos);
            return datos_leidos;
        }
        // MISS de caché
        log_info(process_context->logger, "PID: %d - Cache Miss - Página: %u", process_context->PID, nro_pagina);  
        uint32_t direccion_fisica = address_traductor(nro_pagina, desplazamiento, process_context);
        uint32_t marco = direccion_fisica - desplazamiento;

        void* buffer_pagina = malloc(mem_params->page_size);
        if (!buffer_pagina) {
            log_error(process_context->logger, "PID: %d - Error al alocar memoria para leer página", process_context->PID);
            return NULL;
        }

        if (serialize_read_page_from_mem(process_context, marco, mem_params->page_size) == EXIT_FAILURE) {
            log_error(process_context->logger, "PID: %d - Error al leer página completa desde Memoria", process_context->PID);
            free(buffer_pagina);
            return NULL;
        }

        if(receive_page_content(process_context, mem_params->page_size, buffer_pagina) == EXIT_FAILURE) {
            log_error(process_context->logger, "PID: %d - Error al recibir página desde Memoria", process_context->PID);
            free(buffer_pagina);
            return NULL;
        }

        // Cargar en caché y luego escribir sobre esa copia
        if(cache_load_page(process_context->PID, nro_pagina, buffer_pagina, false, process_context) == EXIT_FAILURE) {
            log_error(process_context->logger, "PID: %d - Error al cargar página en caché", process_context->PID);
            free(buffer_pagina);
            return NULL;
        }
        log_debug(process_context->logger, "PID: %d - Cache Add - Página: %u", process_context->PID, nro_pagina);

        // Página leída
        log_debug(process_context->logger, "PID: %d - Página leída desde caché: %u", process_context->PID, nro_pagina);
        
        free(buffer_pagina);
        return NULL;
    }
    // Si la caché está deshabilitada
    uint32_t direccion_fisica = address_traductor(nro_pagina, desplazamiento, process_context);
    if (serialize_read_page_from_mem(process_context, direccion_fisica, tamanio) == EXIT_FAILURE) {
        log_error(process_context->logger, "PID: %d - Error al leer página desde Memoria", process_context->PID);
        return NULL;
    }
    void* buffer_pagina = malloc(tamanio);
    if(receive_page_content(process_context, tamanio, buffer_pagina) == EXIT_FAILURE) {
        log_error(process_context->logger, "PID: %d - Error al recibir página desde Memoria", process_context->PID);
        return NULL;
    }
    // Log obligatorio Lectura/Escritura Memoria: “PID: <PID> - Acción: <LEER / ESCRIBIR> - Dirección Física: <DIRECCION_FISICA> - Valor: <VALOR LEIDO / ESCRITO>”.
    log_info(process_context->logger, "PID: %d - Accion: LEER - Dirección física: %u - Valor: %s", process_context->PID, direccion_fisica, (char*)buffer_pagina);
    return NULL;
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
        break;
    }
    log_debug(process_context->logger, "Entradas de caché y TLB limpiadas correctamente para el PID %d", process_context->PID);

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
        break;
    }
    log_debug(process_context->logger, "Entradas de caché y TLB limpiadas correctamente para el PID %d", process_context->PID);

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
        break;
    }
    log_debug(process_context->logger, "Entradas de caché y TLB limpiadas correctamente para el PID %d", process_context->PID);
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
