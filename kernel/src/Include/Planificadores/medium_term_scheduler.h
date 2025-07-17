#ifndef MEDIUM_TERM_SCHEDULER_H_
#define MEDIUM_TERM_SCHEDULER_H_

#include <commons/log.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <unistd.h>
#include "../kernel_config.h"
#include "../process_structure.h"
#include "../state_managment.h"
#include "./Include/Communication/KernelConnections.h"
#include "./Include/Communication/KernelMessagSerialization.h"


/**
 * @brief Estructura de argumentos para el hilo del planificador de mediano plazo
 *
 * Contiene todos los recursos necesarios para el funcionamiento del MTS,
 * incluyendo configuración, estado del kernel, y control de suspensión.
 */
typedef struct
{
    t_log *logger;                      ///< Logger para tracking de operaciones del MTS
    t_kernel_config *kernel_config;     ///< Configuración del kernel (TIEMPO_SUSPENSION, etc.)
    volatile bool *kernel_running_flag; ///< Flag para controlar el bucle principal del MTS
} mts_args_t;

/**
 * @brief Estructura para manejar timers de suspensión de procesos
 *
 * Contiene la información necesaria para el timer que suspende procesos
 * que permanecen en BLOCKED por más tiempo del configurado.
 */
typedef struct
{
    uint32_t pid;                       ///< PID del proceso a suspender
    uint32_t suspension_time_ms;        ///< Tiempo de suspensión en milisegundos
    t_log *logger;                      ///< Logger para el timer
    volatile bool *kernel_running_flag; ///< Flag de ejecución del kernel
} suspension_timer_args_t;

// ================================================================================
// FUNCIÓN PRINCIPAL DEL PLANIFICADOR DE MEDIANO PLAZO
// ================================================================================

/**
 * @brief Función principal del hilo del Medium-Term Scheduler
 *
 * Implementa el bucle principal del planificador de mediano plazo, que se encarga
 * de suspender procesos que permanecen en BLOCKED por mucho tiempo y manejar
 * las transiciones entre SUSP_BLOCKED y SUSP_READY.
 *
 * Funcionalidades principales:
 * - Monitorear procesos en estado BLOCKED
 * - Iniciar timers de suspensión cuando un proceso entra a BLOCKED
 * - Mover procesos a SUSP_BLOCKED tras timeout
 * - Comunicar con memoria para operaciones de swap
 * - Liberar memoria y activar LTS cuando corresponde
 *
 * @param args Puntero a estructura mts_args_t con toda la configuración necesaria
 * @return NULL al finalizar la ejecución del hilo
 *
 * @note Esta función debe ejecutarse en un hilo separado
 * @note El MTS coordina con memoria para operaciones de swap
 * @note Activa el LTS cuando se libera memoria por suspensión
 */
void *medium_term_scheduler_loop(void *args);

/**
 * @brief Función del timer de suspensión para procesos individuales
 *
 * Ejecuta el timer que espera TIEMPO_SUSPENSION ms y luego suspende
 * el proceso si aún se encuentra en estado BLOCKED.
 *
 * @param args Puntero a estructura suspension_timer_args_t
 * @return NULL al finalizar
 *
 * @note Se ejecuta en un hilo separado por cada proceso bloqueado
 * @note Solo suspende si el proceso sigue en BLOCKED tras el timeout
 */
void *suspension_timer_thread(void *args);

// ================================================================================
// FUNCIÓN DE INTEGRACIÓN CON EL SISTEMA
// ================================================================================

/**
 * @brief Notifica al MTS que un proceso ha entrado al estado BLOCKED
 *
 * Esta función debe ser llamada desde add_to_blocked_queue() o desde
 * transition_state() cuando un proceso entra al estado BLOCKED para
 * activar el MTS y que inicie el timer de suspensión correspondiente.
 *
 * @param pid PID del proceso que entró a BLOCKED
 * @param logger Logger para tracking de la operación
 *
 * @note Esta función es thread-safe y puede ser llamada desde cualquier contexto
 * @note Si el MTS no está inicializado, la notificación se ignora silenciosamente
 */
void mts_notify_process_blocked(uint32_t pid);

#endif /* MEDIUM_TERM_SCHEDULER_H_ */