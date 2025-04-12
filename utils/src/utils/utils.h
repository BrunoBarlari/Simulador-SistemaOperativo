#ifndef UTILS_H
#define UTILS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include "commons/log.h"
#include "commons/config.h"


// Function prototypes
//TODO: Incluir las otras funciones de utils 
char *get_config(char* path, char* value, t_log* logger); 



#endif // UTILS_H