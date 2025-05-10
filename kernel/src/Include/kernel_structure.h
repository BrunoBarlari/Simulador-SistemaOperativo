#ifndef KERNEL_STRUCTURE_H_
#define KERNEL_STRUCTURE_H_

#include "../../utils/src/utils/utils.h" // Para timespec_diff_ns
#include "../Include/kernel_config.h"
#include <stdint.h>
#include <time.h>
#include <commons/collections/list.h>
#include <pthread.h> // Para pthread_t
//#include "../Include/state_managment.h"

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
    int pid;                // Identificador único del proceso (arranca en 0)
    int pc;                 // Program Counter (arranca en 0)
    t_process_state state;  // Estado actual del proceso
    t_state_metrics ME;     // Métricas de Estado
    t_time_metrics MT;      // Métricas de tiempo por estado
    int size;               // Tamaño del proceso en memoria (solicitado al crear)
    char *pseudocode_file;  // Nombre del archivo de pseudocódigo a ejecutar
    uint32_t table_page_id; // ID de la tabla de páginas de primer nivel (asignado por Memoria)

    // Datos para algoritmos de planificación (SJF/SRT)
    int estimated_burst;             // Estimación de la próxima ráfaga
    int last_real_burst;             // Duración real de la última ráfaga ejecutada
    struct timespec state_init_time; // Timestamp de cuándo entró al estado actual (para calcular MT)

    // Para Planificador de Mediano Plazo (Suspensión)
    pthread_t suspension_timer;  // ID del hilo timer para suspensión (si está en BLOCKED)
    int suspension_timer_active; // Flag para indicar si el timer de suspensión está corriendo

    // Para operaciones de I/O (si está en BLOCKED)
    char *io_device;                 // Nombre del dispositivo de I/O por el que está bloqueado
    int io_time;                     // Tiempo restante o total de la operación de I/O
    struct timespec block_init_time; // Timestamp de cuándo entró a BLOCKED (para timer de suspensión)

} t_pcb;

// Prototipos de funciones (opcional, pero buena práctica)
t_pcb *create_pcb(int pid, char *pseudocode_file, int size, t_kernel_config *config, t_log *logger);
void destroy_pcb(t_pcb *pcb, t_log *logger);
void transition_state(t_pcb *pcb, t_process_state new_state, t_log *logger);
void update_state_metrics(t_pcb *pcb);
void update_time_metrics(t_pcb *pcb, t_process_state old_state);
void print_pcb_metrics(t_pcb *pcb, t_log *logger);
int calculate_next_burst(t_pcb *pcb, t_kernel_config *config);
const char *process_state_to_string(t_process_state state);

#endif /* KERNEL_STRUCTURE_H_ */
