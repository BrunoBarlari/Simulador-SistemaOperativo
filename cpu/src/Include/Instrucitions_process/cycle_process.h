#ifndef CYCLE_PROCESS_H
#define CYCLE_PROCESS_H

#include "Include/cpu_main.h"
#include "Include/Communication/CpuMessageSerialization.h"




//extern struct t_cycle_process * process_context;

void * wait_process(void* args);
void * wait_interrupt(void *args);

void * inst_noop(t_cycle_process *process_context);
void * inst_write(int direccion,char* datos, t_cycle_process *process_context);
void * inst_read(int direccion,int tamaño ,t_cycle_process *process_context);
void * inst_goto(int jump, t_cycle_process* process_context);
void * inst_io(char * dipositivo,int tiempo, t_cycle_process *process_context);
void * inst_init_proc(char* path, int tamaño, t_cycle_process *process_context);
void * inst_dump_memory(t_cycle_process *process_context);
void * inst_exit(t_cycle_process *process_context);

//void* execute(instruccion, t_log* logger);

#endif