#include "Include/Instrucitions_process/cycle_process.h"




void * inst_noop(t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: NOOP", process_context->PID);
    return NULL;
}

void * inst_write(int direccion,char* datos, t_cycle_process *process_context)
{
     log_info(process_context->logger, "## PID: %d - Ejecutando: WRITE - %d %s", process_context->PID, direccion, datos);
    // Hago la traduccion de la direccion 
    uint32_t nro_pagina = calcular_nro_pagina(direccion);
    uint32_t desplazamiento = calcular_desplazamiento(direccion);
    uint32_t tamanio = strlen(datos);

    // Buscar en caché
    void* contenido_pagina = cache_read(process_context->PID, nro_pagina);

    if (contenido_pagina != NULL) {
        // HIT de caché
        log_info(process_context->logger, "PID: %d - Cache Hit - Página: %u", process_context->PID, nro_pagina);

        // Escribo los datos directamente en la caché
        memcpy(contenido_pagina + desplazamiento, datos, tamanio);
        cache_mark_modified(process_context->PID, nro_pagina);
        log_debug(process_context->logger, "PID: %d - Cache Write - Página: %u, Datos: %s", process_context->PID, nro_pagina, datos);
        return NULL;

    } else {
        //MISS de caché
        log_info(process_context->logger, "PID: %d - Cache Miss - Página: %u", process_context->PID, nro_pagina);

        // 1. Obtener marco físico con MMU
        uint32_t direccion_fisica = address_traductor(nro_pagina, desplazamiento, process_context);

        // 2. Obtener inicio de página (alineado)
        uint32_t inicio_pagina_virtual = direccion_fisica - desplazamiento;

        // 3. Reservar buffer y pedir página completa
        void* buffer_pagina = malloc(mem_params->page_size);
        if (!buffer_pagina) {
            log_error(process_context->logger, "PID: %d - Error al alocar memoria para leer página", process_context->PID);
            return NULL;
        }

        // 4. Enviar pedido de lectura de página completa a memoria
        if (!serialize_read_page_from_mem(process_context, inicio_pagina_virtual, mem_params->page_size)) {
            log_error(process_context->logger, "PID: %d - Error al leer página completa desde Memoria", process_context->PID);
            free(buffer_pagina);
            return NULL;
        }
 
        // 5. Cargar en caché
        cache_load_page(process_context->PID, nro_pagina, buffer_pagina, false);
        log_info(process_context->logger, "PID: %d - Cache Add - Página: %u", process_context->PID, nro_pagina);

        // 6. Escribir en caché
        memcpy(buffer_pagina + desplazamiento, datos, tamanio);
        cache_mark_modified(process_context->PID, nro_pagina);

        free(buffer_pagina); // la caché internamente hace malloc

        log_debug(process_context->logger, "PID: %d - Cache Write - Página: %u, Datos: %s", process_context->PID, nro_pagina, datos);
        return NULL;

    }
}

void * inst_read(int direccion,int tamaño ,t_cycle_process *process_context)
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: READ - %d %d", process_context->PID, direccion, tamaño);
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
    serialize_io_instruction(process_context, dipositivo, tiempo);
    return NULL;
}

void * inst_init_proc(char* path, int tamaño, t_cycle_process *process_context) //No bloquea
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: INIT_PROC - %s %d", process_context->PID, path, tamaño);
    serialize_init_proc(process_context->socket_dispatch, path, tamaño, process_context->logger); 
    return NULL;
}

void * inst_dump_memory(t_cycle_process *process_context) //Bloquea
{
    log_info(process_context->logger, "## PID: %d - Ejecutando: DUMP_MEMORY", process_context->PID);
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
    if(send_exit(process_context) != EXIT_SUCCESS) {
        log_error(process_context->logger, "Error al enviar la instrucción de salida");
        return NULL;
    }
    log_debug(process_context->logger, "Instrucción de salida enviada correctamente");
    process_context->process_returned = true; // Marcar el proceso como terminado
    return NULL;
}

