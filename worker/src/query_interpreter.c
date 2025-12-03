#include "query_interpreter.h"
#include "enviar_worker.h"
#include <stdio.h>
#include <stdlib.h>
#include <commons/collections/list.h>
#include <sys/file.h>
#include <string.h>
#include <commons/log.h>
#include <commons/config.h>
/*
t_buffer* crear_buffer_instruccion(const probando* inst) {
    const char* instruccion      = inst->instruccion      ? inst->instruccion      : "";
    const char* file_tag         = inst->file_tag         ? inst->file_tag         : "";
    const char* file             = inst->file             ? inst->file             : "";
    const char* tag              = inst->tag              ? inst->tag              : "";
    const char* direccion        = inst->direccion        ? inst->direccion        : "";
    const char* contenido        = inst->contenido        ? inst->contenido        : "";
    const char* file_tag_destino = inst->file_tag_destino ? inst->file_tag_destino : "";

    uint32_t len_instruccion      = strlen(instruccion) + 1;
    uint32_t len_file_tag         = strlen(file_tag) + 1;
    uint32_t len_file             = strlen(file) + 1;
    uint32_t len_tag              = strlen(tag) + 1;
    uint32_t len_direccion        = strlen(direccion) + 1;
    uint32_t len_contenido        = strlen(contenido) + 1;
    uint32_t len_file_tag_destino = strlen(file_tag_destino) + 1;

    uint32_t total_size = sizeof(uint32_t) * 7
                        + len_instruccion
                        + len_file_tag
                        + len_file
                        + len_tag
                        + len_direccion
                        + len_contenido
                        + len_file_tag_destino
                        + sizeof(uint32_t); // para tamanio

    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = total_size;
    buffer->stream = malloc(buffer->size);

    int desplazamiento = 0;

    memcpy(buffer->stream + desplazamiento, &len_instruccion, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, instruccion, len_instruccion);
    desplazamiento += len_instruccion;

    memcpy(buffer->stream + desplazamiento, &len_file_tag, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, file_tag, len_file_tag);
    desplazamiento += len_file_tag;

    memcpy(buffer->stream + desplazamiento, &len_file, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, file, len_file);
    desplazamiento += len_file;

    memcpy(buffer->stream + desplazamiento, &len_tag, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, tag, len_tag);
    desplazamiento += len_tag;

    memcpy(buffer->stream + desplazamiento, &len_direccion, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, direccion, len_direccion);
    desplazamiento += len_direccion;

    memcpy(buffer->stream + desplazamiento, &len_contenido, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, contenido, len_contenido);
    desplazamiento += len_contenido;

    memcpy(buffer->stream + desplazamiento, &inst->tamanio, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(buffer->stream + desplazamiento, &len_file_tag_destino, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, file_tag_destino, len_file_tag_destino);

    return buffer;
}



t_paquete* crear_paquete_instruccion(const probando* inst, op_code codigo) {
    t_paquete* paquete = crear_paquete(codigo);
    if (paquete->buffer) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
    }
    paquete->buffer = crear_buffer_instruccion(inst);
    return paquete;
}

void enviar_instruccion(int fd_destino, const probando* inst, op_code codigo) {
    t_paquete* paquete = crear_paquete_instruccion(inst, codigo);
    enviar_paquete(paquete, fd_destino);
    eliminar_paquete(paquete);
}*/
t_buffer* crear_buffer_instruccion(const probando* inst) {
    const char* instruccion      = inst->instruccion      ? inst->instruccion      : "";
    const char* file_tag         = inst->file_tag         ? inst->file_tag         : "";
    const char* file             = inst->file             ? inst->file             : "";
    const char* tag              = inst->tag              ? inst->tag              : "";
    const char* direccion        = inst->direccion        ? inst->direccion        : "";
    const char* contenido        = inst->contenido        ? inst->contenido        : "";
    const char* file_tag_destino = inst->file_tag_destino ? inst->file_tag_destino : "";

    uint32_t len_instruccion      = strlen(instruccion) + 1;
    uint32_t len_file_tag         = strlen(file_tag) + 1;
    uint32_t len_file             = strlen(file) + 1;
    uint32_t len_tag              = strlen(tag) + 1;
    uint32_t len_direccion        = strlen(direccion) + 1;
    uint32_t len_contenido        = strlen(contenido) + 1;
    uint32_t len_file_tag_destino = strlen(file_tag_destino) + 1;

    // + sizeof(uint32_t) al final para query_id
    uint32_t total_size = sizeof(uint32_t) * 7
                        + len_instruccion
                        + len_file_tag
                        + len_file
                        + len_tag
                        + len_direccion
                        + len_contenido
                        + len_file_tag_destino
                        + sizeof(uint32_t)   // tamanio
                        + sizeof(uint32_t);  // query_id

    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = total_size;
    buffer->stream = malloc(buffer->size);

    int desplazamiento = 0;

    memcpy(buffer->stream + desplazamiento, &len_instruccion, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, instruccion, len_instruccion);
    desplazamiento += len_instruccion;

    memcpy(buffer->stream + desplazamiento, &len_file_tag, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, file_tag, len_file_tag);
    desplazamiento += len_file_tag;

    memcpy(buffer->stream + desplazamiento, &len_file, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, file, len_file);
    desplazamiento += len_file;

    memcpy(buffer->stream + desplazamiento, &len_tag, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, tag, len_tag);
    desplazamiento += len_tag;

    memcpy(buffer->stream + desplazamiento, &len_direccion, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, direccion, len_direccion);
    desplazamiento += len_direccion;

    memcpy(buffer->stream + desplazamiento, &len_contenido, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, contenido, len_contenido);
    desplazamiento += len_contenido;

    memcpy(buffer->stream + desplazamiento, &inst->tamanio, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(buffer->stream + desplazamiento, &len_file_tag_destino, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    memcpy(buffer->stream + desplazamiento, file_tag_destino, len_file_tag_destino);
    desplazamiento += len_file_tag_destino;

    // ÚLTIMO: query_id
    memcpy(buffer->stream + desplazamiento, &inst->query_id, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    return buffer;
}

t_paquete* crear_paquete_instruccion(const probando* inst, op_code codigo) {
    t_paquete* paquete = crear_paquete(codigo);
    if (paquete->buffer) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
    }
    paquete->buffer = crear_buffer_instruccion(inst);
    return paquete;
}

void enviar_instruccion(int fd_destino, const probando* inst, op_code codigo) {
    t_paquete* paquete = crear_paquete_instruccion(inst, codigo);
    enviar_paquete(paquete, fd_destino);
    eliminar_paquete(paquete);
}
