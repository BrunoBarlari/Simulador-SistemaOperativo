#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "commons/log.h"
#include "commons/config.h"
#include <unistd.h>
#include <string.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <netdb.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <arpa/inet.h>
#include <pthread.h>
#include <errno.h>


// STRUCTS
typedef struct
{
	op_code codigo_operacion;
	t_buffer* buffer;
} t_paquete;



// Function prototypes
// TODO: Incluir las otras funciones de utils
char *get_config(char *path, char *value, t_log *logger);


#endif // UTILS_H