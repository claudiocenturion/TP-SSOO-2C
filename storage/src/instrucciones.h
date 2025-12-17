#ifndef _INSTRUCCIONES_
#define _INSTRUCCIONES_
#include <commons/log.h>
#include <utils/cliente.h>
#include <utils/servidor.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <commons/config.h>
#include <string.h>
#include <stdio.h>
#include <commons/bitarray.h>
#include <commons/config.h>

void crear_file_tag(char* file, char* tag, uint32_t query_id);
char* leer_bloque_logico(const char* file, const char* tag, int nro_bloque_logico, t_log* logger);
void modificar_tamanio(char* file, char* tag, uint32_t tamanio_nuevo, uint32_t query_id);
int enviar_bloque_a_worker(int socket_worker, const char* file, const char* tag, uint16_t nro_logico, t_log* logger, uint8_t query_id);
char* obtener_o_crear_bloque_logico(char* file, char* tag, uint16_t nro_logico, uint8_t query_id);
void inicializar_bloque_fisico(int nro_bloque);
char* leer_bloque_fisico(int nro_bloque);
char* generar_string_lista(t_list* lista);
void escribir_bloque_logico(char* file, char* tag, uint16_t nro_logico, char* contenido, t_log* logger);
void recibir_pagina(int socket_cliente, t_log* logger);
void ejecutar_tag(char* origen_file, char* origen_tag, char* destino_file, char* destino_tag);
int flush_bloque_logico(const char* file, const char* tag, uint16_t nro_logico, const void* buffer, t_log* logger, uint8_t operacion, uint8_t query_id);
void commit_file_tag(const char* file, const char* tag, uint32_t query_id);
void tag_file(const char* file_origen, const char* tag_origen, const char* file_destino, const char* tag_destino, uint32_t query_id);
void delete_file_tag(const char* file, const char* tag, uint32_t query_id);
int buscar_bloque_libre(void);
#endif