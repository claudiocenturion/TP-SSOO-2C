#ifndef _HASH_
#define _HASH_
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
#include <commons/crypto.h>

char* path_blocks_hash_index();
t_config* abrir_blocks_hash_index(void);
void armar_clave_hash(const char* md5, char* buffer, size_t buffer_size);
int buscar_bloque_por_hash(const char* md5);
void registrar_hash_bloque(const char* md5, int nro_bloque_fisico);
char* calcular_hash_bloque_fisico(int nro_bloque);
#endif