#ifndef KERNELMESSAGESERIALIZATION_H_
#define KERNELMESSAGESERIALIZATION_H_

#include <stdint.h>
#include <stdlib.h>
#include "../../io/src/Include/IoMessageSerialization.h"

char *deserialize_send_IoName(int socket_conection);

#endif