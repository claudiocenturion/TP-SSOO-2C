#ifndef QUERY_HANDLER_H_
#define QUERY_HANDLER_H_

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <commons/collections/list.h>
#include <utils/cliente.h>
#include <utils/servidor.h>
#include "estructuras_modulos.h"


typedef struct {
    uint32_t path_len;
    char* path;
    uint8_t prioridad;
} t_query_info;

t_query_info recibir_query_desde_querycontrol(t_buffer* buffer);


t_query_info recibir_datos_query(int fd_origen);


t_buffer* crear_buffer_query(uint32_t path_len, const char* path, uint8_t query_id);
void deserializar_query_buffer(t_buffer* buffer, uint32_t* path_len, char* path, uint8_t* query_id);
t_paquete* crear_paquete_query(uint32_t path_len, const char* path, uint8_t query_id);


void reenviar_query_al_worker(int fd_worker, uint32_t path_len, const char* path, uint8_t query_id);


t_buffer* crear_buffer_pcb(const PCB* pcb);
PCB* deserializar_pcb_de_buffer(t_buffer* buffer);
t_paquete* crear_paquete_pcb(const PCB* pcb, op_code codigo);


void enviar_pcb(int fd_destino, const PCB* pcb, op_code codigo);
PCB* recibir_pcb(int fd_origen, int* out_op_code);
void enviar_query_al_worker(int worker_fd, PCB* query);

#endif
