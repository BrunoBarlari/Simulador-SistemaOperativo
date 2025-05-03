#include "Include/Instrucitions_process/cycle_process.h"

void* execute(instruccion, t_log* logger){
    
    switch (instruccion)
    {
    case NOOP:
        break;

    case WRITE:    
        break;
    
    case READ:
        break;

    case GOTO:    
        break;

    case IO:
        break;

    case INIT_PROC:
        break; 
        
    case DUMP_MEMORY:
        break;

    case EXIT:                    
        break;

    default:

        log_error(logger, "Error: instruccion no reconocida");
        break;
    }


}