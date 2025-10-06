#include "comunicaciones.h"

int main(int argc, char* argv[]) {
    char* PUNTO_MONTAJE;
	char* FRESH_START;
	int PUERTO_ESCUCHA;
	char* LOG_LEVEL;
    int RETARDO_OPERACION;
    int RETARDO_ACCESO_BLOQUE;
    char* archivo_config = argv[1];
    t_config* config;
    config = iniciar_config(archivo_config);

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
    esperar_cliente(server_fd, logger);

    return 0;
}
