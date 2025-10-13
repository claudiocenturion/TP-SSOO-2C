#ifndef UTILS_PCB_IO_H
#define UTILS_PCB_IO_H

#include <stdint.h>
#include <utils/cliente.h>
#include "estructuras_modulos.h"

// Serialización / deserialización a buffers utils
t_buffer* crear_buffer_pcb(const PCB* pcb);
PCB* deserializar_pcb_de_buffer(t_buffer* buffer);

// Envío / recepción con el mismo patrón que enviar_paquete / recibir_operacion
t_paquete* crear_paquete_pcb(const PCB* pcb, op_code codigo);
void enviar_pcb(int fd_destino, const PCB* pcb, op_code codigo);
// IMPORTANTE: el código de operación debe ser filtrado previamente por el switch del receptor
PCB* recibir_pcb(int fd_origen);

#endif // UTILS_PCB_IO_H


