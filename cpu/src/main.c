#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <commons/log.h>

#include "utils/Client/include/client_connection.h"
#include "Include/cpu_config.h"
#include "Include/Communication/CpuCommunicationProtocol.h"
#include "Include/Communication/CpuConnections.h"
#include "Include/Communication/CpuMessageSerialization.h"



int main(int argc, char *argv[])
{
    int socket_dispatch;
    int socket_interrupt;
    int socket_memoria;

    t_log *logger = log_create("Cpu.log", "CPU", 1, LOG_LEVEL_INFO);

    // Cargar configuración desde archivo
    t_cpu_config *config = cargar_configuracion_cpu("src/configs.config", logger);
    if (config == NULL)
    {
        log_error(logger, "Error al cargar la configuración. Finalizando CPU.");
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Establecer nivel de log según configuración
    log_destroy(logger);
    logger = log_create("Cpu.log", "CPU", 1, log_level_from_string(config->LOG_LEVEL));

    // Conexión con el Kernel - puerto dispatch
    if (create_socket_client(logger, config->IP_KERNEL, config->PUERTO_KERNEL_DISPATCH, &socket_dispatch) == -1)
    {
        log_info(logger, "IP: %s", config->IP_KERNEL);
        log_info(logger, "Puerto: %s", config->PUERTO_KERNEL_DISPATCH);
        log_error(logger, "No se pudo establecer conexión con el Kernel (dispatch)");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    // Conexión con el Kernel - puerto interrupt
    if (create_socket_client(logger, config->IP_KERNEL, config->PUERTO_KERNEL_INTERRUPT, &socket_interrupt) == -1)
    {
        log_error(logger, "No se pudo establecer conexión con el Kernel (interrupt)");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    if (create_socket_client(logger, config->IP_MEMORIA, config->PUERTO_MEMORIA, &socket_memoria) == -1)
    {
        log_error(logger, "No se pudo establecer conexión con la memoria");
        destruir_configuracion_cpu(config);
        log_destroy(logger);
        return EXIT_FAILURE;
    }

    log_info(logger, "Conexiones establecidas con el Kernel");
    log_info(logger, "Conexiones establecidas con el Kernel");
    log_info(logger, "Conexiones establecidas con Memoria");
    log_info(logger, "Configuración cargada exitosamente");

    op_code_t hand_shake_dispatch = HANDSHAKEDISPATCH;
    op_code_t hand_shake_interrupt = HANDSHAKEINTERRUPT;
    op_code_t hand_shake_memoria = HANDSHAKEMEMORIA;

    send(socket_dispatch, &hand_shake_dispatch, sizeof(op_code_t), 0);
    log_info(logger, "HandShake de dispatch enviado");
    send(socket_interrupt, &hand_shake_interrupt, sizeof(op_code_t), 0);
    log_info(logger, "HandShake de interrupt enviado");
    send(socket_memoria, &hand_shake_memoria, sizeof(op_code_t), 0);
    log_info(logger, "HandShake a memoria enviado");

    // Aquí va el resto del código de ejecución de la CPU
    
    sleep(20);

    // Liberar recursos
    destruir_configuracion_cpu(config);
    log_destroy(logger);

    return EXIT_SUCCESS;



    

    //-------------------------------------Espera de proceso----------------------------------------------
    semaforo = 0
    bool = false
        while (true)
        {       
            recv

            bool = true

            PID = 

            semaforo_wait
        }  

    while{
        if (bool)
        {
            /* code */
            if (PID = PIDEjecutando)
            {
                /* code */
            }
            
            bool = false
            semaforo_signal
        }
    }


    while (true)
    {
        t_proceso_cpu* struct_proceso;   

        if (!deserialize_process(socket_dispatch,logger,process))
        {
            break;
        }
        
        /*
            struct_proceso{
            int PID;
            char* PC;            
            }
        */

        while (struct_proceso)
        {
            fetch(){
                send(PID,PC);
            };
            PC ++;
            //Fetch Instrucción: “## PID: <PID> - FETCH - Program Counter: <PROGRAM_COUNTER>”.       
            decode(){
                x = deserialize_instruction();
            }
            

            //execute();
            //Lectura/Escritura Memoria: “PID: <PID> - Acción: <LEER / ESCRIBIR> - Dirección
            //Física: <DIRECCION_FISICA> - Valor: <VALOR LEIDO / ESCRITO>”.

            if (deserialize_instruction())
            {   
                //Guardamos en algun lugar los datos de finalizacion del proceso
                send("Termino el proceso");
                struct_proceso = NULL;
            }

            PID = interrupt(socket_interrupt); // Indica el PID que quiere interrumpir
            //Interrupción Recibida: “## Llega interrupción al puerto Interrupt”.
            //Instrucción Ejecutada: “## PID: <PID> - Ejecutando: <INSTRUCCION> - <PARAMETROS>”.

            if (PID = struct_proceso->PID)
            {
                //Devuelvo PID y PC del proceso al kernel
                break;
            }
        }
    }



    /*En este momento, se deberá chequear si el Kernel nos envió una interrupción al PID que se está
    ejecutando, en caso afirmativo, se devuelve el PID y el Program Counter (PC) actualizado al Kernel
    con motivo de la interrupción. Caso contrario, se descarta la interrupción
    */


    //-------------------------------------Decode----------------------------------------------
    // interpreto la instruccion
    /*
    NOOP
    WRITE 0 EJEMPLO_DE_ENUNCIADO
    READ 0 20
    GOTO 0
    IO IMPRESORA 25000
    INIT_PROC proceso1 256
    DUMP_MEMORY
    EXIT
    */
}