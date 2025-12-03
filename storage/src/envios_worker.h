#ifndef _ENVIOS_WORKER_
#define _ENVIOS_WORKER_
#include <stdint.h>
#include <utils/cliente.h>
#include <utils/servidor.h>

typedef struct{
    char* instruccion; //dsp cambiar por Instrucciones instruccion;
    char* file_tag;
    char* file;
    char* tag;   
    char* direccion;
    char* contenido;
    uint32_t tamanio;
    char* file_tag_destino;
    uint32_t query_id;
}probando;



void enviar_tamanio_bloque(int conexion, uint32_t block_size);


t_buffer* crear_buffer_tamanio_bloque(uint32_t block_size);
t_paquete* crear_paquete_tamanio_bloque(uint32_t block_size);


uint32_t recibir_tamanio_bloque(int conexion);
void deserializar_tamanio_bloque_buffer(t_buffer* buffer, uint32_t* block_size);

probando* deserializar_instruccion_de_buffer(t_buffer* buffer);
probando* recibir_instruccion(int fd_origen);
void recibir_mensaje_worker(int fd_origen, t_log* logger);

void enviar_bloque_a_worker(int socket_worker, const char* file, const char* tag, uint16_t nro_pagina, t_log* logger);

#endif