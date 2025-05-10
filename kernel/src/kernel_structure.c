#include "Include/kernel_structure.h"
#include <stdlib.h> // Para malloc, free
#include <stdio.h>  // Para printf en print_pcb_metrics
#include <string.h> // Para strdup, free
#include <time.h>   // Para timespec, clock_gettime

// Función para crear un nuevo PCB
t_pcb *create_pcb(int pid, char *pseudocode_file, int size, t_kernel_config *config, t_log *logger)
{
    if (pseudocode_file == NULL || config == NULL || logger == NULL)
    {
        // Manejar error de parámetros nulos
        perror("Invalid parameters for create_pcb");
        return NULL;
    }

    // Asignar memoria para el nuevo PCB
    // Se recomienda usar malloc y no calloc para evitar inicializar a 0
    // ya que se inicializa en la función de creación.
    {
        t_pcb *new_pcb = malloc(sizeof(t_pcb));
        if (new_pcb == NULL)
        {
            // Manejar error de asignación de memoria
            perror("Failed to allocate memory for PCB");
            return NULL;
        }

        new_pcb->pid = pid;
        new_pcb->pc = 0;      // El PC siempre empieza en 0
        new_pcb->state = NEW; // El estado inicial siempre es NEW
        new_pcb->size = size;
        new_pcb->pseudocode_file = strdup(pseudocode_file); // Copiar el nombre del archivo

        if (new_pcb->pseudocode_file == NULL && pseudocode_file != NULL)
        {
            perror("Failed to duplicate pseudocode file name");
            free(new_pcb);
            return NULL;
        }

        // Inicializar métricas de estado
        memset(&new_pcb->ME, 0, sizeof(t_state_metrics));
        new_pcb->ME.new_count = 1; // El primer estado es NEW

        //? Inicializar métricas de tiempo
        memset(&new_pcb->MT, 0, sizeof(t_time_metrics));
        if (clock_gettime(CLOCK_MONOTONIC_RAW, &new_pcb->state_init_time) == -1)
        {
            perror("Failed to get time for PCB creation");
            // Considerar cómo manejar este error, quizás devolver NULL o loggear
        }

        // Inicializar campos de planificación SJF/SRT (valores iniciales pueden variar según config)
        // TODO: Leer valor inicial de estimación desde config

        new_pcb->estimated_burst = atoi(config->ESTIMACION_INICIAL); // O un valor inicial de config
        new_pcb->last_real_burst = 0.0;

        // Inicializar campos de suspensión
        new_pcb->suspension_timer_active = 0; // Timer no activo inicialmente
        new_pcb->suspension_timer = 0;        // Inicializar ID de hilo

        // Inicializar campos de I/O
        new_pcb->io_device = NULL;
        new_pcb->io_time = 0;
        memset(&new_pcb->block_init_time, 0, sizeof(struct timespec)); // Inicializar tiempo de bloqueo

        // Inicializar ID de tabla de páginas (se asignará después por Memoria)
        new_pcb->table_page_id = (uint32_t)-1; // Usar -1 casteado o UINT32_MAX si se incluye <stdint.h>

        log_info(logger, "“## %i Se crea el proceso - Estado: NEW”", new_pcb->pid);

        // IMPORTANTE: Después de llamar a create_pcb y agregar el PCB resultante a la cola NEW,
        // el código invocador DEBE realizar un sem_post al sem_lts_trigger correspondiente
        // para notificar al Planificador de Largo Plazo.

        add_to_new_queue(new_pcb, logger); 
        

        return new_pcb;
    }
}

// Función para destruir un PCB y liberar memoria
void destroy_pcb(t_pcb *pcb, t_log *logger)
{
    if (pcb != NULL)
    {
        free(pcb->pseudocode_file); // Liberar la copia del nombre del archivo
        free(pcb->io_device);       // Liberar si se asignó memoria para io_device
        // Nota: No intentar cancelar/join suspension_timer aquí si ya terminó o no se creó.
        // La gestión del hilo timer debe hacerse en la lógica de planificación.
        log_info(logger, "“## %i - Finaliza el proceso”", pcb->pid);
        free(pcb);
    }
}

// Función para calcular el tiempo transcurrido entre dos timespec en nanosegundos
uint64_t timespec_diff_ns(struct timespec *start, struct timespec *end)
{
    return (end->tv_sec - start->tv_sec) * 1000000000 + (end->tv_nsec - start->tv_nsec);
}

// Función para actualizar las métricas de tiempo al cambiar de estado
void update_time_metrics(t_pcb *pcb, t_process_state old_state)
{
    struct timespec current_time;
    if (clock_gettime(CLOCK_MONOTONIC_RAW, &current_time) == -1)
    {
        perror("Failed to get time for state transition");
        // TODO: Considerar cómo manejar este error
        return;
    }

    // Calcular tiempo transcurrido en el estado anterior
    uint64_t elapsed_ns = timespec_diff_ns(&pcb->state_init_time, &current_time);

    // Acumular el tiempo en la métrica correspondiente al estado anterior
    switch (old_state)
    {
    case NEW:
        pcb->MT.new_time += elapsed_ns;
        break;
    case READY:
        pcb->MT.ready_time += elapsed_ns;
        break;
    case EXEC:
        pcb->MT.exec_time += elapsed_ns;
        break;
    case BLOCKED:
        pcb->MT.blocked_time += elapsed_ns;
        break;
    case SUSP_READY:
        pcb->MT.susp_ready_time += elapsed_ns;
        break;
    case SUSP_BLOCKED:
        pcb->MT.susp_blocked_time += elapsed_ns;
        break;
    case EXIT:
        pcb->MT.exit_time += elapsed_ns;
        break; // Aunque usualmente será 0 hasta la llamada final
    }

    // Actualizar el tiempo de inicio para el nuevo estado
    pcb->state_init_time = current_time;

    // Si el nuevo estado es BLOCKED, registrar también block_init_time
    if (pcb->state == BLOCKED)
    {
        pcb->block_init_time = current_time;
    }
}

// Función para actualizar las métricas de estado al cambiar de estado
void update_state_metrics(t_pcb *pcb)
{
    if (pcb == NULL)
        return;
    switch (pcb->state)
    {
    // case NEW: // NEW se cuenta solo en create_pcb
    case READY:
        pcb->ME.ready_count++;
        break;
    case EXEC:
        pcb->ME.exec_count++;
        break;
    case BLOCKED:
        pcb->ME.blocked_count++;
        break;
    case SUSP_READY:
        pcb->ME.susp_ready_count++;
        break;
    case SUSP_BLOCKED:
        pcb->ME.susp_blocked_count++;
        break;
    case EXIT:
        pcb->ME.exit_count++;
        break;
    default:
        break; // No contar NEW aquí de nuevo
    }
}

const char *process_state_to_string(t_process_state state)
{
    const char *states[] = {
        "NEW",
        "READY",
        "EXEC",
        "BLOCKED",
        "SUSP_READY",
        "SUSP_BLOCKED",
        "EXIT"};

    if (state >= NEW && state <= EXIT)
    {
        return states[state];
    }
    else
    {
        return "UNKNOWN_STATE";
    }
}

// Función para transicionar un PCB a un nuevo estado
void transition_state(t_pcb *pcb, t_process_state new_state, t_log *logger)
{
    if (pcb == NULL || pcb->state == new_state)
    {
        return; // No hacer nada si el pcb es nulo o ya está en ese estado
    }

    t_process_state old_state = pcb->state;

    // Actualizar métricas de tiempo ANTES de cambiar el estado
    update_time_metrics(pcb, old_state);

    // Cambiar el estado
    pcb->state = new_state;
    log_info(logger, "“## %i Pasa del estado %s al estado %s”", pcb->pid, process_state_to_string(old_state), process_state_to_string(pcb->state));

    // Actualizar contadores de estado DESPUÉS de cambiar el estado
    update_state_metrics(pcb);

    // Lógica adicional según la transición (ej: iniciar/cancelar timers)
    // Esta lógica debería estar en el planificador, no aquí.
    // Ejemplo:
    // if (new_state == BLOCKED) { start_suspension_timer(pcb); }
    // if (old_state == BLOCKED && new_state != SUSP_BLOCKED) { cancel_suspension_timer(pcb); }
}

// Función para imprimir las métricas de un PCB (formato según consigna)
// Asegúrate de llamar a esta función DESPUÉS de que el proceso llegue a EXIT
// y DESPUÉS de llamar a update_time_metrics por última vez.
void print_pcb_metrics(t_pcb *pcb, t_log *logger)
{
    if (pcb == NULL)
        return;

    // Asegurarse de que el tiempo en el último estado se haya calculado
    // Esto es crucial si print_pcb_metrics se llama justo al llegar a EXIT
    // Si se llama después de liberar recursos, el tiempo ya debería estar calculado.
    if (pcb->state == EXIT && pcb->MT.exit_time == 0)
    {
        // Calcular tiempo transcurrido desde que entró a EXIT hasta ahora
        struct timespec current_time;
        if (clock_gettime(CLOCK_MONOTONIC_RAW, &current_time) == 0)
        {
            uint64_t elapsed_ns = timespec_diff_ns(&pcb->state_init_time, &current_time);
            pcb->MT.exit_time += elapsed_ns;
        }
    }

    // Convertir tiempos de ns a ms para el log si se prefiere
    // uint64_t new_ms = pcb->MT.new_time / 1000000;

    // TODO: Usar el logger de las commons en lugar de printf
    log_info(logger, "## (%d) - Métricas de estado: NEW (%d) (%llu ms), READY (%d) (%llu ms), EXEC (%d) (%llu ms), BLOCKED (%d) (%llu ms), SUSP_READY (%d) (%llu ms), SUSP_BLOCKED (%d) (%llu ms), EXIT (%d) (%llu ms)",
             pcb->pid,
             pcb->ME.new_count, (unsigned long long)pcb->MT.new_time / 1000000,
             pcb->ME.ready_count, (unsigned long long)pcb->MT.ready_time / 1000000,
             pcb->ME.exec_count, (unsigned long long)pcb->MT.exec_time / 1000000,
             pcb->ME.blocked_count, (unsigned long long)pcb->MT.blocked_time / 1000000,
             pcb->ME.susp_ready_count, (unsigned long long)pcb->MT.susp_ready_time / 1000000,
             pcb->ME.susp_blocked_count, (unsigned long long)pcb->MT.susp_blocked_time / 1000000,
             pcb->ME.exit_count, (unsigned long long)pcb->MT.exit_time / 1000000);
}

// Función para calcular la próxima estimación de ráfaga (SJF/SRT)
// Nota: 'alpha' debería venir de la configuración del Kernel
// Nota: 'last_real_burst' debe ser actualizado por el planificador cuando
//       un proceso sale de EXEC (en ns o ms, consistentemente).

int calculate_next_burst(t_pcb *pcb, t_kernel_config *config)
{
    int alpha = atof(config->ALFA);

    if (pcb == NULL)
        return 0.0; // O manejar error
    if (alpha < 0.0 || alpha > 1.0)
    {
        // Loggear error o usar valor por defecto
        alpha = 0.5; // Ejemplo de valor por defecto
    }

    // Fórmula SJF: Est(n+1) = alpha * R(n) + (1 - alpha) * Est(n)
    pcb->estimated_burst = alpha * pcb->last_real_burst + (1.0 - alpha) * pcb->estimated_burst;
    return pcb->estimated_burst;
}
