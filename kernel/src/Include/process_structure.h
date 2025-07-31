#ifndef PROCESS_STRUCTURE_H_
#define PROCESS_STRUCTURE_H_

#include <stdint.h>
#include <time.h>
#include <commons/collections/list.h>
#include <pthread.h> // Para pthread_t

// Enumeración de estados posibles para un proceso (según diagrama de 7 estados)
typedef enum
{
    NEW,
    READY,
    EXEC,
    BLOCKED,
    SUSP_READY,
    SUSP_BLOCKED,
    EXIT
} t_process_state;

// Estructura para métricas de estado (ME)
typedef struct
{
    int new_count;
    int ready_count;
    int exec_count;
    int blocked_count;
    int susp_ready_count;
    int susp_blocked_count;
    int exit_count;
} t_state_metrics;

// Estructura para métricas de tiempo por estado (MT)
typedef struct
{
    uint64_t new_time;          // Tiempo acumulado en NEW
    uint64_t ready_time;        // Tiempo acumulado en READY
    uint64_t exec_time;         // Tiempo acumulado en EXEC
    uint64_t blocked_time;      // Tiempo acumulado en BLOCKED
    uint64_t susp_ready_time;   // Tiempo acumulado en SUSP_READY
    uint64_t susp_blocked_time; // Tiempo acumulado en SUSP_BLOCKED
    uint64_t exit_time;         // Tiempo acumulado en EXIT (puede ser 0)
} t_time_metrics;

// Estructura para el PCB (Process Control Block)
typedef struct
{
    uint32_t pid;                // Identificador único del proceso (arranca en 0)
    uint32_t pc;                 // Program Counter (arranca en 0)
    t_process_state state;  // Estado actual del proceso
    t_state_metrics ME;     // Métricas de Estado
    t_time_metrics MT;      // Métricas de tiempo por estado
    uint32_t size;               // Tamaño del proceso en memoria (solicitado al crear)
    char *pseudocode_file;  // Nombre del archivo de pseudocódigo a ejecutar
    uint32_t table_page_id; // ID de la tabla de páginas de primer nivel (asignado por Memoria)

    // Datos para algoritmos de planificación (SJF/SRT)
    uint32_t estimated_burst;             // Estimación de la próxima ráfaga
    uint32_t last_real_burst;             // Duración real de la última ráfaga ejecutada
    struct timespec state_init_time; // Timestamp de cuándo entró al estado actual (para calcular MT)

    // Para Planificador de Mediano Plazo (Suspensión)
    pthread_t suspension_timer;  // ID del hilo timer para suspensión (si está en BLOCKED)
    uint32_t suspension_timer_active; // Flag para indicar si el timer de suspensión está corriendo
    uint32_t suspension_timer_accepted; // Flag para indicar si el timer de suspensión está corriendo

    struct timespec cpu_init_time; // TODO: con esto vamos a usar el sjf

    // Para operaciones de I/O (si está en BLOCKED)
    char *io_device;                 // Nombre del dispositivo de I/O por el que está bloqueado
    uint32_t io_time;                     // Tiempo restante o total de la operación de I/O
    struct timespec block_init_time; // Timestamp de cuándo entró a BLOCKED (para timer de suspensión)

} t_pcb;

#endif // KERNEL_STRUCTURE_H_
