#ifndef _ENVIOS_QUERYS_
#define _ENVIOS_QUERYS_
#include <stdint.h>
#include "utils/cliente.h"
void enviar_path_prioridad(int conexion, char* path, uint8_t prioridad, t_log* logger);

#endif