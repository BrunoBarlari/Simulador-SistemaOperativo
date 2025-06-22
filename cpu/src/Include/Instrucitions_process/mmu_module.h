#ifndef MMU_MODULE_H
#define MMU_MODULE_H
#include "Include/cpu_main.h"

uint32_t address_traductor(uint32_t direccion_logica, int pid, int tamanio_pagina, int entradas_por_tabla, int cantidad_niveles, t_log* logger, struct t_cycle_process* process_context);


#endif // MMU_MODULE_H