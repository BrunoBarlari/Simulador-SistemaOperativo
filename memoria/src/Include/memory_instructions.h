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
    char operand2[50];
} Instruction;

typedef struct {
    int pid;
    int pc;
} t_cpu_request;

// Declaraciones de funciones
int readInstructionsFromFile(const char *filename, Instruction instructions[], int *numInstructions, t_log *logger);
int getInstruction(int socket_cpu, Instruction instructions[], int numInstructions, t_log *logger);

#endif // MEMORY_INSTRUCTIONS_H_
