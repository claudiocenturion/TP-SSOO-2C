#ifndef _ENVIOS_WORKER_
#define _ENVIOS_WORKER_
#include <stdint.h>
#include <utils/cliente.h>
#include <utils/servidor.h>

// =========================
// ENVÍO (Storage -> Worker)
// =========================
void enviar_tamanio_bloque(int conexion, uint32_t block_size);

// Helpers de serialización (opcionales, para uso interno)
t_buffer* crear_buffer_tamanio_bloque(uint32_t block_size);
t_paquete* crear_paquete_tamanio_bloque(uint32_t block_size);

// =========================
// RECEPCIÓN (Worker <- Storage)
// =========================
uint32_t recibir_tamanio_bloque(int conexion);
void deserializar_tamanio_bloque_buffer(t_buffer* buffer, uint32_t* block_size);

#endif