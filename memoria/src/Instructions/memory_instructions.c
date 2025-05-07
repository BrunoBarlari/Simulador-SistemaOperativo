#include "Include/memory_instructions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Implementaciones de funciones
int readInstructionsFromFile(const char *filename, Instruction instructions[], int *numInstructions, t_log *logger) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        log_error(logger, "Error al abrir el archivo de instrucciones: %s", filename);
        return -1;
    }

    char line[MAX_LINE_LENGTH];
    *numInstructions = 0;

    while (fgets(line, sizeof(line), file) != NULL && *numInstructions < MAX_INSTRUCTIONS) {
        line[strcspn(line, "\n")] = '\0';

        if (sscanf(line, "%s %s %d", instructions[*numInstructions].operation, instructions[*numInstructions].operand1, &instructions[*numInstructions].operand2) == 3) {
            (*numInstructions)++;
        } else if (sscanf(line, "%s %s", instructions[*numInstructions].operation, instructions[*numInstructions].operand1) == 2) {
            (*numInstructions)++;
            instructions[*numInstructions - 1].operand2 = 0;
        } else if (sscanf(line, "%s", instructions[*numInstructions].operation) == 1) {
            (*numInstructions)++;
            strcpy(instructions[*numInstructions - 1].operand1, "");
            instructions[*numInstructions - 1].operand2 = 0;
        } else {
            log_warning(logger, "Línea ignorada debido a formato incorrecto: %s", line);
        }
    }

    fclose(file);
    log_info(logger, "Se leyeron %d instrucciones desde el archivo %s", *numInstructions, filename);
    return 0;
}

int sendInstructions(int socket, Instruction instructions[], int numInstructions, t_log *logger) {
    if (send(socket, &numInstructions, sizeof(int), 0) == -1) {
        log_error(logger, "Error al enviar el número de instrucciones");
        return -1;
    }

    for (int i = 0; i < numInstructions; i++) {
        if (send(socket, &instructions[i], sizeof(Instruction), 0) == -1) {
            log_error(logger, "Error al enviar la instrucción %d", i);
            return -1;
        }
    }
    log_info(logger, "Se enviaron %d instrucciones a través del socket %d", numInstructions, socket);
    return 0;
}
