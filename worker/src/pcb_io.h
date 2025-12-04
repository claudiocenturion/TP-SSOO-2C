#ifndef UTILS_PCB_IO_H
#define UTILS_PCB_IO_H

#include <stdint.h>
#include <utils/cliente.h>
#include <utils/servidor.h>
#include "memoria.h"

typedef enum {
    READY,
    EXEC,
    EXIT
} estados;

typedef struct {
    int fd_query;
    char *path_query;
    uint32_t path_length;
    estados estado;
    int tiempo_esperando;
    uint8_t id;
    int prioridad;
    uint16_t pc;
    t_list* tabla_de_paginas;
}PCB;

t_buffer* crear_buffer_pcb(const PCB* pcb);
PCB* deserializar_pcb_de_buffer(t_buffer* buffer);


t_paquete* crear_paquete_pcb(const PCB* pcb, op_code codigo);
void enviar_pcb(int fd_destino, const PCB* pcb, op_code codigo);

PCB* recibir_pcb(int fd_origen);

#endif 


