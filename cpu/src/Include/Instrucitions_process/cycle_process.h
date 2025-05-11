#ifndef CYCLE_PROCESS_H
#define CYCLE_PROCESS_H

#include "Include/cpu_main.h"
#include "utils/utils.h"



//extern struct t_cycle_process * process_context;

void * wait_interrupt(void *args);

void * inst_noop(t_log* logger);
void * inst_write(int direccion,char* datos, t_log* logger);
void * inst_read(int direccion,int tamaño ,t_log* logger);
void * inst_goto(int jump, t_log* logger);
void * inst_io(char * dipositivo,int tiempo, t_log* logger);
void * inst_init_proc(char* path, int tamaño, t_log* logger);
void * inst_dump_memory(t_log* logger);
void * inst_exit(t_log* logger);

//void* execute(instruccion, t_log* logger);

#endif