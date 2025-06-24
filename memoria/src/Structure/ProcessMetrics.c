#include "../Include/Structure/ProcessMetrics.h"
#include <string.h>
#include <commons/log.h>

/**
 * Inicializa una estructura ProcessMetrics con valores por defecto
 * @param metrics Puntero a la estructura ProcessMetrics a inicializar
 * @param pid ID del proceso
 */
void init_process_metrics(ProcessMetrics *metrics, uint32_t pid)
{
    if (metrics == NULL)
        return;

    metrics->pid = pid;
    metrics->amount_page_table_accesses = 0;
    metrics->amount_instructions_asked = 0;
    metrics->amount_swaped = 0;
    metrics->amount_principal_memory_used = 0;
    metrics->amount_written = 0;
    metrics->amount_read = 0;
}

/**
 * Registra las métricas de un proceso destruido según el formato obligatorio de la consigna
 * @param metrics Puntero a la estructura ProcessMetrics a leer
 * @param logger Logger para registrar las métricas
 */
void read_process_metrics(const ProcessMetrics *metrics, t_log *logger)
{
    if (metrics == NULL)
    {
        log_error(logger, "Error: Métricas del proceso no válidas");
        return;
    }

    if (logger == NULL)
    {
        return; // No se puede loguear sin logger
    }

    // Formato obligatorio según consigna:
    // "## PID: <PID> - Proceso Destruido - Métricas - Acc.T.Pág: <ATP>; Inst.Sol.: <Inst.Sol.>; SWAP: <SWAP>; Mem.Prin.: <Mem.Prin.>; Lec.Mem.: <Lec.Mem.>; Esc.Mem.: <Esc.Mem.>"
    log_info(logger, "## PID: %u - Proceso Destruido - Métricas - Acc.T.Pag: %u; Inst.Sol.: %u; SWAP: %u; Mem.Prin.: %u; Lec.Mem.: %u; Esc.Mem.: %u",
             metrics->pid,
             metrics->amount_page_table_accesses,
             metrics->amount_instructions_asked,
             metrics->amount_swaped,
             metrics->amount_principal_memory_used,
             metrics->amount_read,
             metrics->amount_written);
}

/**
 * Obtiene una métrica específica por su nombre
 * @param metrics Puntero a la estructura ProcessMetrics
 * @param metric_name Nombre de la métrica a obtener
 * @return Valor de la métrica o -1 si no se encuentra
 */
int32_t get_metric_by_name(const ProcessMetrics *metrics, const char *metric_name)
{
    if (metrics == NULL || metric_name == NULL)
        return -1;

    if (strcmp(metric_name, "page_table_accesses") == 0)
    {
        return metrics->amount_page_table_accesses;
    }
    else if (strcmp(metric_name, "instructions_asked") == 0)
    {
        return metrics->amount_instructions_asked;
    }
    else if (strcmp(metric_name, "swaped") == 0)
    {
        return metrics->amount_swaped;
    }
    else if (strcmp(metric_name, "principal_memory_used") == 0)
    {
        return metrics->amount_principal_memory_used;
    }
    else if (strcmp(metric_name, "written") == 0)
    {
        return metrics->amount_written;
    }
    else if (strcmp(metric_name, "read") == 0)
    {
        return metrics->amount_read;
    }

    return -1; // Métrica no encontrada
}

/**
 * Actualiza una métrica específica incrementándola en un valor
 * @param metrics Puntero a la estructura ProcessMetrics
 * @param metric_name Nombre de la métrica a actualizar
 * @param increment Valor a incrementar
 * @return 0 si fue exitoso, -1 si hubo error
 */
int update_metric(ProcessMetrics *metrics, const char *metric_name, uint32_t increment)
{
    if (metrics == NULL || metric_name == NULL)
        return -1;

    if (strcmp(metric_name, "page_table_accesses") == 0)
    {
        metrics->amount_page_table_accesses += increment;
    }
    else if (strcmp(metric_name, "instructions_asked") == 0)
    {
        metrics->amount_instructions_asked += increment;
    }
    else if (strcmp(metric_name, "swaped") == 0)
    {
        metrics->amount_swaped += increment;
    }
    else if (strcmp(metric_name, "principal_memory_used") == 0)
    {
        metrics->amount_principal_memory_used += increment;
    }
    else if (strcmp(metric_name, "written") == 0)
    {
        metrics->amount_written += increment;
    }
    else if (strcmp(metric_name, "read") == 0)
    {
        metrics->amount_read += increment;
    }
    else
    {
        return -1; // Métrica no encontrada
    }

    return 0;
}

/**
 * Registra las métricas de un proceso activo para debugging (formato simplificado)
 * @param metrics Puntero a la estructura ProcessMetrics
 * @param logger Logger para registrar el resumen
 */
void log_metrics_summary(const ProcessMetrics *metrics, t_log *logger)
{
    if (metrics == NULL || logger == NULL)
        return;

    log_debug(logger, "## PID: %u - Métricas actuales - Acc.T.Pag: %u; Inst.Sol.: %u; SWAP: %u; Mem.Prin.: %u; Lec.Mem.: %u; Esc.Mem.: %u",
              metrics->pid,
              metrics->amount_page_table_accesses,
              metrics->amount_instructions_asked,
              metrics->amount_swaped,
              metrics->amount_principal_memory_used,
              metrics->amount_read,
              metrics->amount_written);
}
