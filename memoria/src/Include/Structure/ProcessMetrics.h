#ifndef PROCESS_METRICS_H
#define PROCESS_METRICS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <sys/time.h>
#include <commons/log.h>

typedef struct
{
    uint32_t pid;

    uint32_t amount_page_table_accesses;
    uint32_t amount_instructions_asked;
    uint32_t amount_swaped;
    uint32_t amount_principal_memory_used;
    uint32_t amount_written;
    uint32_t amount_read;

} ProcessMetrics;

// Declaraciones de funciones
void init_process_metrics(ProcessMetrics *metrics, uint32_t pid);
void read_process_metrics(const ProcessMetrics *metrics, t_log *logger);
int32_t get_metric_by_name(const ProcessMetrics *metrics, const char *metric_name);
int update_metric(ProcessMetrics *metrics, const char *metric_name, uint32_t increment);
void log_metrics_summary(const ProcessMetrics *metrics, t_log *logger);

#endif // PROCESS_METRICS_H