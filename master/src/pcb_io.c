#include "pcb_io.h"
#include <stdlib.h>
#include <string.h>
#include <utils/cliente.h>
#include <utils/servidor.h>
t_buffer* crear_buffer_pcb(const PCB* pcb) {
    uint32_t path_length = pcb->path_length;
    int payload_size = sizeof(int32_t)
                     + sizeof(uint32_t)
                     + path_length
                     + sizeof(uint8_t)
                     + sizeof(int32_t)
                     + sizeof(uint8_t)
                     + sizeof(int32_t)
                     + sizeof(uint16_t);

    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = payload_size;
    buffer->stream = malloc(buffer->size);

    int desplazamiento = 0;
    memcpy(buffer->stream + desplazamiento, &pcb->fd_query, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(buffer->stream + desplazamiento, &path_length, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(buffer->stream + desplazamiento, pcb->path_query, path_length);
    desplazamiento += path_length;

    uint8_t estado_u8 = (uint8_t) pcb->estado;
    memcpy(buffer->stream + desplazamiento, &estado_u8, sizeof(uint8_t));
    desplazamiento += sizeof(uint8_t);

    memcpy(buffer->stream + desplazamiento, &pcb->tiempo_esperando, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(buffer->stream + desplazamiento, &pcb->id, sizeof(uint8_t));
    desplazamiento += sizeof(uint8_t);

    memcpy(buffer->stream + desplazamiento, &pcb->prioridad, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(buffer->stream + desplazamiento, &pcb->pc, sizeof(uint16_t));

    return buffer;
}

PCB* deserializar_pcb_de_buffer(t_buffer* buffer) {
    PCB* pcb = malloc(sizeof(PCB));
    int desplazamiento = 0;
    uint32_t path_length = 0;

    memcpy(&pcb->fd_query, buffer->stream + desplazamiento, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(&path_length, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    pcb->path_length = path_length;

    pcb->path_query = malloc(path_length);
    memcpy(pcb->path_query, buffer->stream + desplazamiento, path_length);
    desplazamiento += path_length;

    uint8_t estado_u8;
    memcpy(&estado_u8, buffer->stream + desplazamiento, sizeof(uint8_t));
    pcb->estado = (estados) estado_u8;
    desplazamiento += sizeof(uint8_t);

    memcpy(&pcb->tiempo_esperando, buffer->stream + desplazamiento, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(&pcb->id, buffer->stream + desplazamiento, sizeof(uint8_t));
    desplazamiento += sizeof(uint8_t);

    memcpy(&pcb->prioridad, buffer->stream + desplazamiento, sizeof(int32_t));
    desplazamiento += sizeof(int32_t);

    memcpy(&pcb->pc, buffer->stream + desplazamiento, sizeof(uint16_t));
    //pcb->tabla_de_paginas = NULL;
    sem_init(&pcb->sem_aging_query, 0, 0);
    return pcb;
}

t_paquete* crear_paquete_pcb(const PCB* pcb, op_code codigo) {
    t_paquete* paquete = crear_paquete(codigo);
    if (paquete->buffer) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
    }
    paquete->buffer = crear_buffer_pcb(pcb);
    return paquete;
}

void enviar_pcb(int fd_destino, const PCB* pcb, op_code codigo) {
    t_paquete* paquete = crear_paquete_pcb(pcb, codigo);
    enviar_paquete(paquete, fd_destino);
    eliminar_paquete(paquete);
}

PCB* recibir_pcb(int fd_origen) {
    int size;
    void* payload = recibir_buffer(&size, fd_origen);
    if (payload == NULL) return NULL;

    t_buffer buffer = { .size = size, .stream = payload };
    PCB* pcb = deserializar_pcb_de_buffer(&buffer);
    free(payload);
    return pcb;
}


