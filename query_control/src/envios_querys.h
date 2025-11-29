#ifndef _ENVIOS_QUERYS_
#define _ENVIOS_QUERYS_
#include <stdint.h>
#include "utils/cliente.h"
void enviar_path_prioridad(int conexion, char* path, uint8_t prioridad, t_log* logger);
void recibir_lectura(int socket_cliente, t_log* logger);
#endif