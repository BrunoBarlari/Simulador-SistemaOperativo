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
// FUNCIONES DE INICIALIZACIÓN Y CONFIGURACIÓN
// ================================================================================

/**
 * @brief Inicializa el sistema MTS con la configuración necesaria
 *
 * Esta función debe ser llamada antes de usar cualquier otra función del MTS.
 * Inicializa las variables globales necesarias para el funcionamiento del sistema.
 *
 * @param logger Logger para tracking de operaciones
 * @param config Configuración del kernel (contiene TIEMPO_SUSPENSION)
 * @param kernel_running_flag Flag de ejecución del kernel
 * @return 0 en éxito, -1 en error
 *
 * @note Esta función es thread-safe
 * @note Debe ser llamada una sola vez al iniciar el kernel
 */
int initialize_mts_system(t_log *logger, t_kernel_config *config, volatile bool *kernel_running_flag);

/**
 * @brief Finaliza el sistema MTS y libera recursos
 *
 * Limpia todas las variables globales del MTS. Debe ser llamada
 * durante el shutdown del kernel.
 *
 * @note Esta función es thread-safe
 */
void finalize_mts_system(void);

// ================================================================================
// FUNCIONES DE INTEGRACIÓN CON EL SISTEMA
// ================================================================================

/**
 * @brief Función principal para iniciar timer de suspensión de un proceso específico
 *
 * ESTA ES LA FUNCIÓN QUE DEBES USAR cuando un proceso se mete a la lista de bloqueados.
 *
 * Funcionalidad:
 * - Arranca un timer por el tiempo configurado en TIEMPO_SUSPENSION
 * - Hace un usleep por ese tiempo
 * - Una vez finalizado checkea si el proceso sigue en estado BLOCKED
 * - Si sigue bloqueado, lo pasa a SUSP_BLOCKED
 * - Si ya no se encuentra en BLOCKED, mata el hilo automáticamente
 *
 * Checkeos que se realizan:
 * - Verifica que el MTS esté inicializado
 * - Verifica que el proceso exista
 * - Verifica que el proceso no tenga ya un timer activo
 * - Verifica que el proceso esté en estado BLOCKED
 * - Verifica que el kernel siga ejecutándose durante el timer
 * - Verifica que el proceso siga en BLOCKED al finalizar el timer
 *
 * @param pid PID del proceso que entró a BLOCKED
 *
 * @note Se levanta un hilo independiente por cada proceso que llama a esta función
 * @note Es thread-safe y puede ser llamada desde cualquier contexto
 * @note Si el proceso sale de BLOCKED antes del timeout, el hilo se termina automáticamente
 */
void start_suspension_timer_for_process(uint32_t pid);

/**
 * @brief Notifica al MTS que un proceso ha entrado al estado BLOCKED
 *
 * Esta función debe ser llamada desde add_to_blocked_queue() o desde
 * transition_state() cuando un proceso entra al estado BLOCKED para
 * activar el MTS y que inicie el timer de suspensión correspondiente.
 *
 * @param pid PID del proceso que entró a BLOCKED
 *
 * @note Esta función es thread-safe y puede ser llamada desde cualquier contexto
 * @note Si el MTS no está inicializado, la notificación se ignora silenciosamente
 * @note Internamente llama a start_suspension_timer_for_process()
 */
void mts_notify_process_blocked(uint32_t pid);

/**
 * @brief Cancela el timer de suspensión cuando un proceso sale de BLOCKED
 *
 * Esta función debe ser llamada cuando un proceso sale del estado BLOCKED
 * (por ejemplo, cuando termina su I/O) para cancelar su timer de suspensión
 * y evitar que sea suspendido innecesariamente.
 *
 * @param pid PID del proceso que salió de BLOCKED
 *
 * @note Esta función es thread-safe y puede ser llamada desde cualquier contexto
 * @note Si el proceso no tiene timer activo, la función no hace nada
 * @note El hilo del timer se terminará automáticamente al detectar la cancelación
 */
void mts_cancel_suspension_timer(uint32_t pid);
#endif /* MEDIUM_TERM_SCHEDULER_H_ */