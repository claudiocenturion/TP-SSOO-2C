#ifndef _ERRORES_
#define _ERRORES_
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

//t_fs_error validar_filetag_existe(const char* PUNTO_MONTAJE, const char* file, const char* tag, char* meta_out, size_t n);
//t_fs_error validar_filetag_no_existe(const char* PUNTO_MONTAJE, const char* file, const char* tag);
//t_fs_error validar_no_commited_para_escritura(t_config* meta);
//t_fs_error validar_rango_rw(t_config* meta, uint32_t offset, uint32_t size);
//t_fs_error validar_truncate_multiplo(uint32_t nuevo_tamanio, uint32_t block_size);
// Paths
void storage_enviar_ok(int sock_worker, uint32_t query_id);
void storage_enviar_error(int sock_worker, uint32_t query_id, t_fs_error err);
void storage_enviar_read_ok(int sock_worker, uint32_t query_id, const char* data);
t_fs_error validar_filetag_existe(const char* punto_montaje,
                                  const char* file, const char* tag,
                                  char* meta_out, size_t n);

t_fs_error validar_filetag_no_existe(const char* punto_montaje,
                                     const char* file, const char* tag);

// Estado
t_fs_error validar_no_commited_para_escritura(t_config* meta);

// Rangos (READ/WRITE en bytes)
t_fs_error validar_rango_rw_bytes(t_config* meta, uint32_t offset, uint32_t size);

// TRUNCATE
t_fs_error validar_truncate_multiplo(uint32_t nuevo_tamanio, uint32_t block_size);

// Espacio (bloques físicos)
t_fs_error validar_hay_espacio_para_bloques(uint32_t bloques_necesarios, t_bitarray* bitmap);
#endif