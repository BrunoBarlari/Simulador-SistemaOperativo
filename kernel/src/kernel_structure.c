#include "Include/kernel_structure.h"

uint32_t id = 0;

// =============================================================================
// FUNCIONES DE GESTIÓN DE PCB
// =============================================================================

t_pcb *create_pcb(char *pseudocode_file, int size, t_kernel_config *config, t_log *logger)
{
    if (!pseudocode_file || !config || !logger)
    {
        perror("Invalid parameters for create_pcb");
        return NULL;
    }

    t_pcb *new_pcb = malloc(sizeof(t_pcb));
    if (!new_pcb)
    {
        perror("Failed to allocate memory for PCB");
        return NULL;
    }

    // Inicializar identificadores y estado básico
    new_pcb->pid = id++;
    new_pcb->pc = 0;
    new_pcb->state = NEW;
    new_pcb->size = size;

    // Copiar nombre del archivo de pseudocódigo
    new_pcb->pseudocode_file = strdup(pseudocode_file);
    if (!new_pcb->pseudocode_file && pseudocode_file)
    {
        perror("Failed to duplicate pseudocode file name");
        free(new_pcb);
        return NULL;
    }

    // Inicializar métricas
    _initialize_state_metrics(new_pcb);
    _initialize_time_metrics(new_pcb);

    // Configurar planificación SJF/SRT
    _initialize_scheduling_fields(new_pcb, config);

    // Configurar campos de suspensión e I/O
    _initialize_suspension_fields(new_pcb);
    _initialize_io_fields(new_pcb);

    // Asignar ID de tabla de páginas (será configurado por Memoria)
    new_pcb->table_page_id = UINT32_MAX;

    log_info(logger, "## %i Se crea el proceso - Estado: NEW", new_pcb->pid);
    add_to_new_queue(new_pcb, logger);
    add_to_pcb_list(new_pcb);

    return new_pcb;
}

void destroy_pcb(t_pcb *pcb, t_log *logger)
{
    if (!pcb)
        return;

    log_info(logger, "## %i - Finaliza el proceso", pcb->pid);

    free(pcb->pseudocode_file);
    free(pcb->io_device);
    free(pcb);
}

// =============================================================================
// FUNCIONES AUXILIARES DE INICIALIZACIÓN
// =============================================================================

static void _initialize_state_metrics(t_pcb *pcb)
{
    memset(&pcb->ME, 0, sizeof(t_state_metrics));
    pcb->ME.new_count = 1; // El primer estado es NEW
}

static void _initialize_time_metrics(t_pcb *pcb)
{
    memset(&pcb->MT, 0, sizeof(t_time_metrics));

    if (clock_gettime(CLOCK_MONOTONIC_RAW, &pcb->state_init_time) == -1)
    {
        perror("Failed to get time for PCB creation");
    }
}

static void _initialize_scheduling_fields(t_pcb *pcb, t_kernel_config *config)
{
    pcb->estimated_burst = atoi(config->ESTIMACION_INICIAL);
    pcb->last_real_burst = 0.0;
}

static void _initialize_suspension_fields(t_pcb *pcb)
{
    pcb->suspension_timer_active = 0;
    pcb->suspension_timer = 0;
}

static void _initialize_io_fields(t_pcb *pcb)
{
    pcb->io_device = NULL;
    pcb->io_time = 0;
    memset(&pcb->block_init_time, 0, sizeof(struct timespec));
}

// =============================================================================
// FUNCIONES DE MÉTRICAS Y TIEMPO
// =============================================================================

uint64_t timespec_diff_ns(struct timespec *start, struct timespec *end)
{
    return (end->tv_sec - start->tv_sec) * 1000000000ULL +
           (end->tv_nsec - start->tv_nsec);
}

void update_time_metrics(t_pcb *pcb, t_process_state old_state)
{
    struct timespec current_time;
    if (clock_gettime(CLOCK_MONOTONIC_RAW, &current_time) == -1)
    {
        perror("Failed to get time for state transition");
        return;
    }

    uint64_t elapsed_ns = timespec_diff_ns(&pcb->state_init_time, &current_time);

    // Acumular tiempo según el estado anterior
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
        break;
    }

    // Actualizar tiempo de inicio para el nuevo estado
    pcb->state_init_time = current_time;

    // Registrar tiempo de bloqueo si corresponde
    if (pcb->state == BLOCKED)
    {
        pcb->block_init_time = current_time;
    }
}

void update_state_metrics(t_pcb *pcb)
{
    if (!pcb)
        return;

    switch (pcb->state)
    {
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
        break; // NEW ya se cuenta en create_pcb
    }
}

void print_pcb_metrics(t_pcb *pcb, t_log *logger)
{
    if (!pcb)
        return;

    // Asegurar que el tiempo en EXIT esté calculado
    if (pcb->state == EXIT && pcb->MT.exit_time == 0)
    {
        struct timespec current_time;
        if (clock_gettime(CLOCK_MONOTONIC_RAW, &current_time) == 0)
        {
            uint64_t elapsed_ns = timespec_diff_ns(&pcb->state_init_time, &current_time);
            pcb->MT.exit_time += elapsed_ns;
        }
    }

    log_info(logger,
             "## (%d) - Métricas de estado: "
             "NEW (%d) (%llu ms), "
             "READY (%d) (%llu ms), "
             "EXEC (%d) (%llu ms), "
             "BLOCKED (%d) (%llu ms), "
             "SUSP_READY (%d) (%llu ms), "
             "SUSP_BLOCKED (%d) (%llu ms), "
             "EXIT (%d) (%llu ms)",
             pcb->pid,
             pcb->ME.new_count, (unsigned long long)(pcb->MT.new_time / 1000000),
             pcb->ME.ready_count, (unsigned long long)(pcb->MT.ready_time / 1000000),
             pcb->ME.exec_count, (unsigned long long)(pcb->MT.exec_time / 1000000),
             pcb->ME.blocked_count, (unsigned long long)(pcb->MT.blocked_time / 1000000),
             pcb->ME.susp_ready_count, (unsigned long long)(pcb->MT.susp_ready_time / 1000000),
             pcb->ME.susp_blocked_count, (unsigned long long)(pcb->MT.susp_blocked_time / 1000000),
             pcb->ME.exit_count, (unsigned long long)(pcb->MT.exit_time / 1000000));
}

// =============================================================================
// FUNCIONES UTILITARIAS
// =============================================================================

const char *process_state_to_string(t_process_state state)
{
    static const char *states[] = {
        "NEW", "READY", "EXEC", "BLOCKED",
        "SUSP_READY", "SUSP_BLOCKED", "EXIT"};

    return (state >= NEW && state <= EXIT) ? states[state] : "UNKNOWN_STATE";
}

int calculate_next_burst(t_pcb *pcb, t_kernel_config *config)
{
    if (!pcb || !config)
        return 0;

    double alpha = atof(config->ALFA);

    // Validar rango de alpha
    if (alpha < 0.0 || alpha > 1.0)
    {
        alpha = 0.5; // Valor por defecto
    }

    // Fórmula SJF: Est(n+1) = alpha * R(n) + (1 - alpha) * Est(n)
    pcb->estimated_burst = alpha * pcb->last_real_burst +
                           (1.0 - alpha) * pcb->estimated_burst;

    return pcb->estimated_burst;
}

//TODO: calculate remaining burst con el cpu init time y el estimated burst y despues con eso desalojo al que más le queda de todas las cpus