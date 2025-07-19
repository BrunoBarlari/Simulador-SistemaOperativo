#ifndef GLOBALS_H_
#define GLOBALS_H_

#include "memory_structure.h" // Asegúrate de que la definición de memory_module_t esté disponible

// 'extern' le dice al compilador: "esta variable existe, pero está definida en otro archivo .c".
extern memory_module_t* g_memory_module;

#endif /* GLOBALS_H_ */