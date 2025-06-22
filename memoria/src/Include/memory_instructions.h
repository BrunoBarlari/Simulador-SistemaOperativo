#ifndef MEMORY_INSTRUCTIONS_H_
#define MEMORY_INSTRUCTIONS_H_

// ========== Commons Library ==========
#include <commons/log.h>

// ========== Memory Instruction Constants ==========

/**
 * @brief Maximum number of instructions per process
 *
 * Defines the upper limit for instruction storage in memory
 * to prevent unbounded memory allocation.
 */
#define MAX_INSTRUCTIONS 256

/**
 * @brief Maximum length for instruction text lines
 *
 * Sets the buffer size for parsing instruction lines from
 * pseudocode files, ensuring safe string operations.
 */
#define MAX_LINE_LENGTH 128

// ========== Instruction Management Structures ==========

/**
 * @brief Process instruction representation
 *
 * Represents a single process instruction loaded from pseudocode
 * files. Contains operation code and operands for CPU execution.
 * Central to the instruction fetch and execution simulation.
 */
typedef struct
{
    char operation[20]; ///< Instruction operation code (e.g., "SET", "SUM", "MOV")
    char operand1[50];  ///< First operand (register, variable, or value)
    int operand2;       ///< Second operand (typically numeric value)
} Instruction;

/**
 * @brief CPU instruction request context
 *
 * Contains process identification and program counter information
 * for instruction fetch requests from CPU cores. Used for
 * coordinating instruction delivery during execution cycles.
 */
typedef struct
{
    int pid; ///< Process identifier requesting instruction
    int pc;  ///< Program counter for instruction address
} t_cpu_request;

// ========== Instruction Management Functions ==========

/**
 * @brief Loads process instructions from pseudocode file
 *
 * Parses pseudocode file and loads all process instructions into
 * memory for subsequent CPU execution. Performs syntax validation
 * and instruction format verification during loading.
 *
 * @param filename       Path to process pseudocode file
 * @param instructions   Array to store loaded instructions
 * @param numInstructions Output parameter for instruction count
 * @param logger         Logger instance for file operations
 *
 * @return int 0 on successful loading, -1 on file or parsing error
 *
 * @note Validates instruction syntax and operand formats
 * @note Supports various instruction types (SET, SUM, MOV, etc.)
 * @note Critical for process initialization and memory allocation
 * @note Implements bounds checking to prevent buffer overflows
 */
int readInstructionsFromFile(const char *filename, Instruction instructions[],
                             int *numInstructions, t_log *logger);

/**
 * @brief Retrieves instruction for CPU execution request
 *
 * Processes CPU instruction fetch requests and returns the appropriate
 * instruction based on process ID and program counter. Central to the
 * CPU-memory instruction fetch protocol.
 *
 * @param socket_cpu      CPU communication socket
 * @param instructions    Array of loaded process instructions
 * @param numInstructions Total number of available instructions
 * @param logger         Logger instance for instruction fetch operations
 *
 * @return int 0 on successful instruction delivery, -1 on fetch error
 *
 * @note Validates program counter bounds to prevent invalid access
 * @note Implements instruction fetch timing simulation
 * @note Critical for CPU execution cycle coordination
 * @note Handles end-of-program conditions gracefully
 */
int getInstruction(int socket_cpu, Instruction instructions[],
                   int numInstructions, t_log *logger);

#endif // MEMORY_INSTRUCTIONS_H_
