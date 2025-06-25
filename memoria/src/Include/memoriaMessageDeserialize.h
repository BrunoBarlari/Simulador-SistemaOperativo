#ifndef MEMORIA_MESSAGE_DESERIALIZATION_H_
#define MEMORIA_MESSAGE_DESERIALIZATION_H_

#include <stdint.h>
#include "../../utils/src/utils/utils.h"


uint32_t deserialize_ask_for_space(int socket_connection, op_code_t* received_op_code);
void serialize_answer_space(bool answer, int socket_connection);

#endif /* MEMORIA_MESSAGE_DESERIALIZATION_H_ */ 