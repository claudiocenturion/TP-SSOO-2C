#include "comunicaciones.h"
#include "file_system.h"
#include <unistd.h>

int main(int argc, char* argv[]) {
    char* PUNTO_MONTAJE;
	char* FRESH_START;
	int PUERTO_ESCUCHA;
	char* LOG_LEVEL;
    int RETARDO_OPERACION;
    int RETARDO_ACCESO_BLOQUE;
    char* archivo_config = argv[1];

    t_config* config;
    t_config* config_superblock;
    t_config* config_hash_index;
    bitarray_t* bitarray;

    config = iniciar_config(archivo_config);
    config_superblock = iniciar_config("superblock.config");
    config_hash_index = iniciar_config("blocks_hash_index.config");
    
    uint32_t fs_size = config_get_int_value(config_superblock, "FS_SIZE");
    uint32_t block_size = config_get_int_value(config_superblock, "BLOCK_SIZE");

    bitarray = bitarray_create_with_mode(fs_size);

    PUNTO_MONTAJE = config_get_string_value (config, "PUNTO_MONTAJE");
    FRESH_START = config_get_string_value (config, "FRESH_START");
    PUERTO_ESCUCHA= config_get_int_value (config, "PUERTO_ESCUCHA");
    LOG_LEVEL = config_get_string_value (config, "LOG_LEVEL");
    RETARDO_OPERACION = config_get_int_value (config, "RETARDO_OPERACION");
    RETARDO_ACCESO_BLOQUE = config_get_int_value (config, "RETARDO_ACCESO_BLOQUE");



    int log_level_storage = level_del_log(LOG_LEVEL);

    t_log* logger =  iniciar_logger("storage.log","STORAGE_LOGGER", log_level_storage);
	log_info(logger, "Hola! Soy un log");

    int server_fd = iniciar_servidor(PUERTO_ESCUCHA, logger);
    log_info(logger, "Servidor listo para recibir al cliente");

    if(access("superblock.config", F_OK) == -1 || access("blocks_hash_index.config", F_OK) == -1 && access){
        log_error(logger, "No se puede iniciar el filesystem");
        return 1;
    }
    inicializar_file_system(PUNTO_MONTAJE, FRESH_START, logger);
    esperar_cliente(server_fd, logger);
    config_destroy (config);
    config_destroy(config_superblock);
    config_destroy(config_hash_index);
    log_destroy(logger);
    return 0;
}
