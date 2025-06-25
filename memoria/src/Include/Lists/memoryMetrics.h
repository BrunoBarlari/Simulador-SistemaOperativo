#ifndef MEMORY_METRICS_H
#define MEMORY_METRICS_H

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <commons/collections/list.h>
#include <commons/log.h>
#include "../Structure/ProcessMetrics.h"

// Lista global de métricas de procesos activos
extern t_list *process_metrics_list;

// Funciones para manejo de la lista de métricas
void init_process_metrics_list(void);
void add_process_metrics(uint32_t pid);
ProcessMetrics *get_process_metrics(uint32_t pid);
bool process_metrics_exists(uint32_t pid);
void update_process_metric(uint32_t pid, const char *metric_name, uint32_t increment);
void log_and_remove_process_metrics(uint32_t pid, t_log *logger);
void destroy_process_metrics_list(void);

// Funciones auxiliares para búsqueda
ProcessMetrics *find_metrics_by_pid(uint32_t pid);
void free_process_metrics(ProcessMetrics *metrics);

#endif // MEMORY_METRICS_H