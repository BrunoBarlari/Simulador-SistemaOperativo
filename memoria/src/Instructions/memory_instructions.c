#include "Include/memory_instructions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int readInstructionsFromFile(const char *filename, Instruction instructions[], int *numInstructions, t_log *logger)
{
    FILE *file = fopen(filename, "r");
    if (file == NULL)
    {
        log_error(logger, "Error al abrir el archivo de instrucciones: %s", filename);
        return -1;
    }

    char line[MAX_LINE_LENGTH];
    *numInstructions = 0;

    while (fgets(line, sizeof(line), file) != NULL && *numInstructions < MAX_INSTRUCTIONS)
    {
        line[strcspn(line, "\n")] = '\0';

        if (sscanf(line, "%s %s %d", instructions[*numInstructions].operation, instructions[*numInstructions].operand1, &instructions[*numInstructions].operand2) == 3)
        {
            (*numInstructions)++;
        }
        else if (sscanf(line, "%s %s", instructions[*numInstructions].operation, instructions[*numInstructions].operand1) == 2)
        {
            (*numInstructions)++;
            instructions[*numInstructions - 1].operand2 = 0;
        }
        else if (sscanf(line, "%s", instructions[*numInstructions].operation) == 1)
        {
            (*numInstructions)++;
            strcpy(instructions[*numInstructions - 1].operand1, "");
            instructions[*numInstructions - 1].operand2 = 0;
        }
        else
        {
            log_warning(logger, "Línea ignorada debido a formato incorrecto: %s", line);
        }
    }

    fclose(file);
    log_debug(logger, "Se leyeron %d instrucciones desde el archivo %s", *numInstructions, filename);
    return 0;
}

// Función para obtener una instrucción de la memoria, dado el PID y PC
int getInstruction(int socket_cpu, Instruction instructions[], int numInstructions, t_log *logger)
{
    t_cpu_request cpu_request;
    Instruction instruction_to_send;
    int instruction_found = 0;

    // Recibir la solicitud de la CPU (PID y PC)
    if (recv(socket_cpu, &cpu_request, sizeof(t_cpu_request), 0) == -1)
    {
        log_error(logger, "Error al recibir la solicitud de la CPU");
        return -1;
    }
    log_debug(logger, "Recibida solicitud de CPU. PID: %d, PC: %d", cpu_request.pid, cpu_request.pc);

    // Buscar la instrucción correspondiente en la lista de instrucciones
    if (cpu_request.pc >= 0 && cpu_request.pc < numInstructions)
    {
        instruction_to_send = instructions[cpu_request.pc];
        instruction_found = 1;
    }

    // Enviar la instrucción a la CPU
    if (instruction_found)
    {
        if (send(socket_cpu, &instruction_to_send, sizeof(Instruction), 0) == -1)
        {
            log_error(logger, "Error al enviar la instrucción a la CPU");
            return -1;
        }
        log_debug(logger, "Instrucción enviada a CPU. Operacion: %s, Operando1: %s, Operando2: %d",
                  instruction_to_send.operation, instruction_to_send.operand1, instruction_to_send.operand2);
    }
    else
    {
        log_error(logger, "No se encontró la instrucción en la dirección PC: %d", cpu_request.pc);
        // Enviar una instrucción vacía o un código de error para indicar que no se encontró
        Instruction empty_instruction = {"", "", -1}; // Instrucción vacía
        if (send(socket_cpu, &empty_instruction, sizeof(Instruction), 0) == -1)
        {
            log_error(logger, "Error al enviar la instrucción vacía a la CPU");
            return -1;
        }
        return -1;
    }

    return 0;
}
