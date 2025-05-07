#ifndef MEMORY_INSTRUCTIONS_H_
#define MEMORY_INSTRUCTIONS_H_

#include <commons/log.h>

// Definiciones
#define MAX_INSTRUCTIONS 256
#define MAX_LINE_LENGTH 128

// Estructura para representar una instrucción
typedef struct {
    char operation[20];
    char operand1[50];
    int operand2;
} Instruction;

// Declaraciones de funciones
int readInstructionsFromFile(const char *filename, Instruction instructions[], int *numInstructions, t_log *logger);
int sendInstructions(int socket, Instruction instructions[], int numInstructions, t_log *logger);

#endif // MEMORY_INSTRUCTIONS_H_
