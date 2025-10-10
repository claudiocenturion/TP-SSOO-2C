#ifndef _STORAGE_
#define _STORAGE_

// Configuraciones globales del Storage
#include <commons/config.h>
#include <commons/log.h>

extern char* PUNTO_MONTAJE;
extern char* FRESH_START;
extern int PUERTO_ESCUCHA;
extern char* LOG_LEVEL;
extern int RETARDO_OPERACION;
extern int RETARDO_ACCESO_BLOQUE;

// Variables del superblock.config
extern uint32_t FS_SIZE;
extern uint32_t BLOCK_SIZE;

extern t_config* config;
extern t_config* config_superblock;
extern t_config* config_hash_index;
extern t_log* logger;

// Inicializa las variables globales de configuración
void storage_init_config(const char* config_path);

#endif
