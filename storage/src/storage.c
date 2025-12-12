
#include "comunicaciones.h"
#include "file_system.h"
#include "storage.h"
#include <unistd.h>
#include <commons/config.h>
#include <commons/log.h>
#include <stdlib.h>
#include <string.h>

char* PUNTO_MONTAJE;
char* FRESH_START;
int PUERTO_ESCUCHA;
char* LOG_LEVEL;
int RETARDO_OPERACION;
int RETARDO_ACCESO_BLOQUE;
uint32_t FS_SIZE;
uint32_t BLOCK_SIZE;

t_log* logger;
t_config* config;
t_config* config_superblock;

void storage_init_config(const char* config_path) {
    config = config_create(config_path);

    PUNTO_MONTAJE = strdup(config_get_string_value(config, "PUNTO_MONTAJE"));
    FRESH_START = config_get_string_value(config, "FRESH_START");
    PUERTO_ESCUCHA = config_get_int_value(config, "PUERTO_ESCUCHA");
    LOG_LEVEL = config_get_string_value(config, "LOG_LEVEL");
    RETARDO_OPERACION = config_get_int_value(config, "RETARDO_OPERACION");
    RETARDO_ACCESO_BLOQUE = config_get_int_value(config, "RETARDO_ACCESO_BLOQUE");

    // superblock (si existe)
    char super_path[512];
    //sprintf(super_path, "%s/superblock.config", PUNTO_MONTAJE);
    //if (access(super_path, F_OK) == 0) {
        config_superblock = config_create("superblock.config");
        FS_SIZE = config_get_int_value(config_superblock, "FS_SIZE");
        BLOCK_SIZE = config_get_int_value(config_superblock, "BLOCK_SIZE");
    //} else {
    //    FS_SIZE = 4096;
    //  BLOCK_SIZE = 128;
    //}

    int log_level_storage = level_del_log(LOG_LEVEL);
    logger = iniciar_logger("storage.log", "STORAGE", log_level_storage);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printf("Uso: ./storage <ruta_config>\n");
        return EXIT_FAILURE;
    }
    
    storage_init_config(argv[1]);

    log_info(logger, "Hola! Soy un log");
    inicializar_file_system(PUNTO_MONTAJE, FRESH_START, logger);

    int server_fd = iniciar_servidor(PUERTO_ESCUCHA, logger);
    log_info(logger, "Servidor listo para recibir al cliente");
    esperar_cliente(server_fd, logger);

    guardar_bitmap(PUNTO_MONTAJE,logger);

    config_destroy(config);
    if (config_superblock) config_destroy(config_superblock);
    log_destroy(logger);

    return 0;
}
