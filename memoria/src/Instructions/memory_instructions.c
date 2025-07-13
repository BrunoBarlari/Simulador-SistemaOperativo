#include "Include/memory_instructions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>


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
