#ifndef _FILE_SYSTEM_
#define _FILE_SYSTEM_
#include <commons/log.h>
#include <utils/cliente.h>
#include <utils/servidor.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <commons/config.h>
#include <string.h>
#include <commons/bitarray.h>
#include <commons/config.h>
// Inicializa el file system, si fresh_start es TRUE, crea un filesystem nuevo, si es FALSE, carga el filesystem existente
void inicializar_file_system(char* punto_montaje, char* fresh_start, t_log* logger);

void crear_filesystem(char* punto_montaje, t_log* logger);//Leer super_block.config

void cargar_filesystem_existente(char* punto_montaje, t_log* logger);

void crear_file(char* punto_montaje, char* file_tag, t_log* logger);

#endif