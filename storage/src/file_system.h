#ifndef FILE_SYSTEM_H_
#define FILE_SYSTEM_H_

#include <commons/log.h>
#include <utils/cliente.h>
#include <utils/servidor.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <commons/config.h>
#include <string.h>
#include <commons/bitarray.h>
#include <commons/config.h>
extern t_bitarray* bitmap;
void crear_filesystem(const char* punto_montaje, t_log* logger, uint32_t fs_size, uint32_t block_size);
void inicializar_file_system(const char* punto_montaje, const char* fresh_start_flag, t_log* logger);
void crear_bitmap(const char* punto_montaje,t_log* logger);
void guardar_bitmap(const char* punto_montaje, t_log* logger);
//int buscar_bloque_libre(void);
void cargar_bitmap_existente(const char* punto_montaje,t_log* logger);
void ocupar_bloque(int index);
void liberar_bloque(int index);

#endif