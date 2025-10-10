#ifndef QUERY_HANDLER_H_
#define QUERY_HANDLER_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <commons/collections/list.h>
#include <utils/cliente.h>
#include <utils/servidor.h>
#include "estructuras_modulos.h"

// =========================
// ESTRUCTURAS DE DATOS
// =========================
typedef struct {
    uint32_t path_len;
    char* path;
    uint8_t prioridad;
} t_query_info;

t_query_info recibir_query_desde_querycontrol(t_buffer* buffer);


t_buffer* crear_buffer_query(uint32_t path_len, const char* path, uint8_t query_id);
void deserializar_query_buffer(t_buffer* buffer, uint32_t* path_len, char* path, uint8_t* query_id);
t_paquete* crear_paquete_query(uint32_t path_len, const char* path, uint8_t query_id);


void reenviar_query_al_worker(int fd_worker, uint32_t path_len, const char* path, uint8_t query_id);

// =========================
// PCB: serialización y deserialización Master <-> Worker
// Protocolo payload (en orden):
// [int32_t fd_query]
// [uint32_t path_length]
// [char path_query[path_length]]
// [uint8_t estado]
// [int32_t tiempo_esperando]
// [uint8_t id]
// [int32_t prioridad]
// [uint8_t pc]
// =========================
t_buffer* crear_buffer_pcb(const PCB* pcb);
PCB* deserializar_pcb_de_buffer(t_buffer* buffer);
t_paquete* crear_paquete_pcb(const PCB* pcb, op_code codigo);

// Envío/Recepción de PCB por socket (usa utils: recibir_operacion/recibir_buffer)
void enviar_pcb(int fd_destino, const PCB* pcb, op_code codigo);
PCB* recibir_pcb(int fd_origen, int* out_op_code);

#endif
