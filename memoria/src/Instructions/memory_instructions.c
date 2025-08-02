#include "Include/memory_instructions.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>


// int readInstructionsFromFile(const char *filename, Instruction instructions[], int *numInstructions, t_log *logger) {
//     FILE *file = fopen(filename, "r");
//     if (file == NULL) {
//         log_error(logger, "Error al abrir el archivo de instrucciones: %s", filename);
//         return -1;
//     }

//     char line[MAX_LINE_LENGTH];
//     *numInstructions = 0;

//     while (fgets(line, sizeof(line), file) != NULL && *numInstructions < MAX_INSTRUCTIONS) {
//         line[strcspn(line, "\n")] = '\0';

//         if (sscanf(line, "%s %s %d", instructions[*numInstructions].operation, instructions[*numInstructions].operand1, &instructions[*numInstructions].operand2) == 3) {
//             (*numInstructions)++;
//         } else if (sscanf(line, "%s %s", instructions[*numInstructions].operation, instructions[*numInstructions].operand1) == 2) {
//             (*numInstructions)++;
//             instructions[*numInstructions - 1].operand2 = 0;
//         } else if (sscanf(line, "%s", instructions[*numInstructions].operation) == 1) {
//             (*numInstructions)++;
//             strcpy(instructions[*numInstructions - 1].operand1, "");
//             instructions[*numInstructions - 1].operand2 = 0;
//         } else {
//             log_warning(logger, "Línea ignorada debido a formato incorrecto: %s", line);
//         }
//     }

//     fclose(file);
//     log_info(logger, "Se leyeron %d instrucciones desde el archivo %s", *numInstructions, filename);
//     return 0;
// }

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

        char op[32], arg1[128], arg2[128];
        int n = sscanf(line, "%s %s %s", op, arg1, arg2);

        Instruction *inst = &instructions[*numInstructions];
        strcpy(inst->operation, op);

        if (strcmp(op, "NOOP") == 0 || strcmp(op, "DUMP_MEMORY") == 0 || strcmp(op, "EXIT") == 0) {
            inst->operand1[0] = '\0';
            inst->operand2[0] = '\0';
            (*numInstructions)++;
        }
        else if (strcmp(op, "WRITE") == 0 && n == 3) {
            // WRITE <direccion> <datos>
            strcpy(inst->operand1, arg1); // dirección
            strcpy(inst->operand2, arg2); // datos (string sin espacios)
            (*numInstructions)++;
        }
        else if (strcmp(op, "READ") == 0 && n == 3) {
            // READ <direccion> <tamaño>
            strcpy(inst->operand1, arg1); // dirección
            strcpy(inst->operand2, arg2); // tamaño
            (*numInstructions)++;
        }
        else if (strcmp(op, "GOTO") == 0 && n == 2) {
            // GOTO <valor>
            strcpy(inst->operand1, arg1); // valor
            inst->operand2[0] = '\0';
            (*numInstructions)++;
        }
        else if (strcmp(op, "IO") == 0 && n == 3) {
            // IO <dispositivo> <tiempo>
            strcpy(inst->operand1, arg1); // dispositivo
            strcpy(inst->operand2, arg2); // tiempo
            (*numInstructions)++;    // tiempo
        }
        else if (strcmp(op, "INIT_PROC") == 0 && n == 3) {
            // INIT_PROC <archivo> <tamaño>
            strcpy(inst->operand1, arg1); // path
            strcpy(inst->operand2, arg2); // tamaño
            (*numInstructions)++;
        }
        else {
            log_warning(logger, "Línea ignorada debido a formato incorrecto: %s", line);
        }
    }

    fclose(file);
    log_debug(logger, "Se leyeron %d instrucciones desde el archivo %s", *numInstructions, filename);
    return 0;
}
