#include "envios_worker.h"
#include "file_system.h"
#include "comunicaciones.h"
#include <utils/cliente.h>
#include <utils/servidor.h>
#include <stdlib.h>
#include <string.h>
#include <commons/bitarray.h>


extern uint32_t BLOCK_SIZE;
extern char* PUNTO_MONTAJE;
//t_bitarray* bitmap; 

t_buffer* crear_buffer_tamanio_bloque(uint32_t block_size) {
    t_buffer* buffer = malloc(sizeof(t_buffer));
    buffer->size = sizeof(uint32_t);
    buffer->stream = malloc(buffer->size);
    memcpy(buffer->stream, &block_size, sizeof(uint32_t));
    return buffer;
}

t_paquete* crear_paquete_tamanio_bloque(uint32_t block_size) {
    t_paquete* paquete = crear_paquete(PAQUETE); // o un op_code específico si lo definen
    if (paquete->buffer) {
        free(paquete->buffer->stream);
        free(paquete->buffer);
    }
    paquete->buffer = crear_buffer_tamanio_bloque(block_size);
    return paquete;
}



void enviar_tamanio_bloque(int conexion, uint32_t block_size) {
    // Crear paquete serializado
    t_paquete* paquete = crear_paquete_tamanio_bloque(block_size);
    
    // Enviar usando utils
    enviar_paquete(paquete, conexion);
    
    // Liberar memoria
    eliminar_paquete(paquete);
}



void deserializar_tamanio_bloque_buffer(t_buffer* buffer, uint32_t* block_size) {
    memcpy(block_size, buffer->stream, sizeof(uint32_t));
}

uint32_t recibir_tamanio_bloque(int conexion) {

    int cod_op = recibir_operacion(conexion);
    if (cod_op == -1) return 0; 
    
    int size;
    void* payload = recibir_buffer(&size, conexion);
    if (payload == NULL) return 0;
    
    t_buffer buffer = { .size = size, .stream = payload };
    uint32_t block_size;
    deserializar_tamanio_bloque_buffer(&buffer, &block_size);
    
    free(payload);
    return block_size;
}

probando* deserializar_instruccion_de_buffer(t_buffer* buffer) {
    probando* inst = malloc(sizeof(probando));
    int desplazamiento = 0;
    uint32_t len_aux = 0;

    memcpy(&len_aux, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    inst->instruccion = malloc(len_aux);
    memcpy(inst->instruccion, buffer->stream + desplazamiento, len_aux);
    desplazamiento += len_aux;

    memcpy(&len_aux, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    inst->file_tag = malloc(len_aux);
    memcpy(inst->file_tag, buffer->stream + desplazamiento, len_aux);
    desplazamiento += len_aux;

    memcpy(&len_aux, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    inst->file = malloc(len_aux);
    memcpy(inst->file, buffer->stream + desplazamiento, len_aux);
    desplazamiento += len_aux;

    memcpy(&len_aux, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    inst->tag = malloc(len_aux);
    memcpy(inst->tag, buffer->stream + desplazamiento, len_aux);
    desplazamiento += len_aux;

    memcpy(&len_aux, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    inst->direccion = malloc(len_aux);
    memcpy(inst->direccion, buffer->stream + desplazamiento, len_aux);
    desplazamiento += len_aux;

    memcpy(&len_aux, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    inst->contenido = malloc(len_aux);
    memcpy(inst->contenido, buffer->stream + desplazamiento, len_aux);
    desplazamiento += len_aux;

    memcpy(&inst->tamanio, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);

    memcpy(&len_aux, buffer->stream + desplazamiento, sizeof(uint32_t));
    desplazamiento += sizeof(uint32_t);
    inst->file_tag_destino = malloc(len_aux);
    memcpy(inst->file_tag_destino, buffer->stream + desplazamiento, len_aux);

    return inst;
}

probando* recibir_instruccion(int fd_origen) {
    uint32_t size;
    void* payload = recibir_buffer(&size, fd_origen);
    if (payload == NULL) return NULL;

    t_buffer buffer = { .size = size, .stream = payload };
    probando* inst = deserializar_instruccion_de_buffer(&buffer);
    free(payload);
    return inst;
}

void recibir_mensaje_worker(int fd_origen, t_log* logger) {
    probando* inst = recibir_instruccion(fd_origen);
    if (inst == NULL) {
        log_error(logger, "Error al recibir instrucción del Worker");
        return;
    }

    log_info(logger, "Instrucción recibida:");
    log_info(logger, " - instruccion: %s", inst->instruccion);
    log_info(logger, " - file_tag: %s", inst->file_tag);
    log_info(logger, " - file: %s", inst->file);
    log_info(logger, " - tag: %s", inst->tag);
    log_info(logger, " - direccion: %s", inst->direccion);
    log_info(logger, " - contenido: %s", inst->contenido);
    log_info(logger, " - tamanio: %u", inst->tamanio);
    log_info(logger, " - file_tag_destino: %s", inst->file_tag_destino);

    
    free(inst->instruccion);
    free(inst->file_tag);
    free(inst->file);
    free(inst->tag);
    free(inst->direccion);
    free(inst->contenido);
    free(inst->file_tag_destino);
    free(inst);
}


/*void enviar_bloque_a_worker(int socket_worker, const char* file, const char* tag, uint16_t nro_pagina, t_log* logger) {
    
    char path2[512];
    sprintf(path2, "%s/files/%s/%s/metadata.config", PUNTO_MONTAJE, file, tag);
    
    char path[512];
    sprintf(path, "%s/files/%s/%s/logical_blocks/%06d.dat", PUNTO_MONTAJE, file, tag, nro_pagina);

    FILE* bloque = fopen(path, "rb");
    char buffer[BLOCK_SIZE];
    memset(buffer, 0, BLOCK_SIZE);
    if (bloque == NULL) {
        log_error(logger, "No se pudo abrir el bloque logico: %s", path);
    } else {
        fread(buffer, 1, BLOCK_SIZE, bloque);
        fclose(bloque);
        log_info(logger, "Bloque logico %d leido correctamente de %s:%s", nro_pagina, file, tag);
    }

    // Enviar el contenido del bloque al Worker
    if (send(socket_worker, buffer, BLOCK_SIZE, 0) == -1) {
        log_error(logger, "Error al enviar bloque %d al Worker", nro_pagina);
    } else {
        log_info(logger, "Bloque logico %d enviado correctamente al Worker", nro_pagina);
    }
}*/
