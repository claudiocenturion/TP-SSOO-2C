#ifndef _ENVIOS_WORKERS_
#define _ENVIOS_WORKERS_
#include <stdint.h>
#include <utils/cliente.h>
void enviar_identificador(int conexion, uint16_t prioridad);
uint32_t recibir_tamanio_bloque(int conexion);
void deserializar_tamanio_bloque_buffer(t_buffer* buffer, uint32_t* block_size);

#endif