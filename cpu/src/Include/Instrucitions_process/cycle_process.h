#ifndef CYCLE_PROCESS_H
#define CYCLE_PROCESS_H

#include "Include/cpu_main.h"
#include "Include/Communication/CpuMessageSerialization.h"
#include "Include/cpu_main.h"
#include "Include/Instrucitions_process/mmu_module.h"
#include "Include/Instrucitions_process/mmu_module.h"
#include "Include/Instrucitions_process/tlb_module.h"
#include "Include/Instrucitions_process/cache_module.h"

void * inst_noop(t_cycle_process *process_context);
void * inst_write(int direccion,char* datos, t_cycle_process *process_context);
void * inst_read(int direccion,int tamanio ,t_cycle_process *process_context);
void * inst_goto(int jump, t_cycle_process* process_context);
void * inst_io(char * dipositivo,int tiempo, t_cycle_process *process_context);
void * inst_init_proc(char* path, int tamanio, t_cycle_process *process_context);
void * inst_dump_memory(t_cycle_process *process_context);
void * inst_exit(t_cycle_process *process_context);
int clear_process_entries(t_cycle_process *process_context);

//void* execute(instruccion, t_log* logger);

#endif