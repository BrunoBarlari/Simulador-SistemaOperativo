#include "../Include/Lists/memoryMetrics.h"

// Lista global de métricas de procesos activos
t_list *process_metrics_list = NULL;

/**
 * Inicializa la lista global de métricas de procesos
 * Debe llamarse antes de usar otras funciones
 */
void init_process_metrics_list(void)
{
    if (process_metrics_list == NULL)
    {
        process_metrics_list = list_create();
    }
}

/**
 * Agrega un nuevo proceso a la lista de métricas
 * @param pid ID del proceso a agregar
 */
void add_process_metrics(uint32_t pid)
{
    if (process_metrics_list == NULL)
    {
        // Opcional: inicializar automáticamente o registrar error
        return;
    }

    // Verificar si ya existe un proceso con este PID
    if (process_metrics_exists(pid))
    {
        return; // Ya existe, no agregar duplicado
    }

    ProcessMetrics *new_metrics = malloc(sizeof(ProcessMetrics));
    if (new_metrics == NULL)
    {
        perror("Fallo al asignar memoria para métricas del proceso");
        return;
    }

    init_process_metrics(new_metrics, pid);
    list_add(process_metrics_list, new_metrics);
}

/**
 * Obtiene las métricas de un proceso específico
 * @param pid ID del proceso
 * @return Puntero a ProcessMetrics o NULL si no se encuentra
 */
ProcessMetrics *get_process_metrics(uint32_t pid)
{
    return find_metrics_by_pid(pid);
}

/**
 * Verifica si existen métricas para un proceso dado
 * @param pid ID del proceso
 * @return true si existe, false en caso contrario
 */
bool process_metrics_exists(uint32_t pid)
{
    return find_metrics_by_pid(pid) != NULL;
}

/**
 * Actualiza una métrica específica de un proceso
 * @param pid ID del proceso
 * @param metric_name Nombre de la métrica a actualizar
 * @param increment Valor a incrementar
 */
void update_process_metric(uint32_t pid, const char *metric_name, uint32_t increment)
{
    ProcessMetrics *metrics = find_metrics_by_pid(pid);
    if (metrics != NULL)
    {
        update_metric(metrics, metric_name, increment);
    }
}

/**
 * Registra las métricas del proceso y lo remueve de la lista
 * @param pid ID del proceso
 * @param logger Logger para registrar las métricas
 */
void log_and_remove_process_metrics(uint32_t pid, t_log *logger)
{
    if (process_metrics_list == NULL || list_is_empty(process_metrics_list))
    {
        return;
    }

    for (int i = 0; i < list_size(process_metrics_list); i++)
    {
        ProcessMetrics *metrics = (ProcessMetrics *)list_get(process_metrics_list, i);
        if (metrics->pid == pid)
        {
            // Registrar métricas según formato obligatorio de la consigna
            read_process_metrics(metrics, logger);

            // Remover de la lista y liberar memoria
            list_remove(process_metrics_list, i);
            free_process_metrics(metrics);
            return;
        }
    }
}

/**
 * Destruye la lista completa y libera toda la memoria
 */
void destroy_process_metrics_list(void)
{
    if (process_metrics_list == NULL)
    {
        return;
    }

    // Liberar todas las métricas de procesos
    for (int i = 0; i < list_size(process_metrics_list); i++)
    {
        ProcessMetrics *metrics = (ProcessMetrics *)list_get(process_metrics_list, i);
        free_process_metrics(metrics);
    }

    // Destruir la lista
    list_destroy(process_metrics_list);
    process_metrics_list = NULL;
}

/**
 * Función auxiliar para buscar métricas por PID
 * @param pid ID del proceso a buscar
 * @return Puntero a ProcessMetrics o NULL si no se encuentra
 */
ProcessMetrics *find_metrics_by_pid(uint32_t pid)
{
    if (process_metrics_list == NULL || list_is_empty(process_metrics_list))
    {
        return NULL;
    }

    for (int i = 0; i < list_size(process_metrics_list); i++)
    {
        ProcessMetrics *metrics = (ProcessMetrics *)list_get(process_metrics_list, i);
        if (metrics->pid == pid)
        {
            return metrics;
        }
    }
    return NULL;
}

/**
 * Libera la memoria de una estructura ProcessMetrics
 * @param metrics Puntero a la estructura a liberar
 */
void free_process_metrics(ProcessMetrics *metrics)
{
    if (metrics != NULL)
    {
        free(metrics);
    }
}