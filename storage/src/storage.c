#include "comunicaciones.h"
#include "file_system.h"
#include "storage.h"
#include <unistd.h>

// Definición de variables globales
char* PUNTO_MONTAJE = NULL;
char* FRESH_START = NULL;
int PUERTO_ESCUCHA = 0;
char* LOG_LEVEL = NULL;
int RETARDO_OPERACION = 0;
int RETARDO_ACCESO_BLOQUE = 0;

// Variables del superblock.config
uint32_t FS_SIZE = 0;
uint32_t BLOCK_SIZE = 0;

t_config* config = NULL;
t_config* config_superblock = NULL;
t_config* config_hash_index = NULL;
t_log* logger = NULL;

void storage_init_config(const char* config_path) {
    config = iniciar_config((char*)config_path);
    config_superblock = iniciar_config("superblock.config");
    config_hash_index = iniciar_config("blocks_hash_index.config");
    
    // Variables del config principal
    PUNTO_MONTAJE = config_get_string_value(config, "PUNTO_MONTAJE");
    FRESH_START = config_get_string_value(config, "FRESH_START");
    PUERTO_ESCUCHA = config_get_int_value(config, "PUERTO_ESCUCHA");
    LOG_LEVEL = config_get_string_value(config, "LOG_LEVEL");
    RETARDO_OPERACION = config_get_int_value(config, "RETARDO_OPERACION");
    RETARDO_ACCESO_BLOQUE = config_get_int_value(config, "RETARDO_ACCESO_BLOQUE");

    // Variables del superblock.config
    FS_SIZE = config_get_int_value(config_superblock, "FS_SIZE");
    BLOCK_SIZE = config_get_int_value(config_superblock, "BLOCK_SIZE");

    int log_level_storage = level_del_log(LOG_LEVEL);
    logger = iniciar_logger("storage.log", "STORAGE_LOGGER", log_level_storage);
}

int main(int argc, char* argv[]) {
    const char* archivo_config = argv[1];
    
    storage_init_config(archivo_config);
    log_info(logger, "Hola! Soy un log");

    int server_fd = iniciar_servidor(PUERTO_ESCUCHA, logger);
    log_info(logger, "Servidor listo para recibir al cliente");

    if(access("superblock.config", F_OK) == -1 || access("blocks_hash_index.config", F_OK) == -1){
        log_error(logger, "No se puede iniciar el filesystem");
        return 1;
    }
    
    inicializar_file_system(PUNTO_MONTAJE, FRESH_START, logger);
    esperar_cliente(server_fd, logger);
    
    config_destroy(config);
    config_destroy(config_superblock);
    config_destroy(config_hash_index);
    log_destroy(logger);
    return 0;
}
