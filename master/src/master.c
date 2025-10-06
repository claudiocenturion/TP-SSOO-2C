#include "comunicaciones.h"



int main(int argc, char* argv[]) {


    char* TIEMPO_AGING;
	char* ALGORITMO_PLANIFICACION;
	int PUERTO_ESCUCHA;
	char* LOG_LEVEL;
    char* archivo_config = argv[1];
    t_config* config;
    config = iniciar_config(archivo_config);

    TIEMPO_AGING = config_get_string_value (config, "TIEMPO_AGING");
    ALGORITMO_PLANIFICACION = config_get_string_value (config, "ALGORITMO_PLANIFICACION");
    PUERTO_ESCUCHA= config_get_int_value (config, "PUERTO_ESCUCHA");
    LOG_LEVEL = config_get_string_value (config, "LOG_LEVEL");

    int log_level_master = level_del_log(LOG_LEVEL);

    t_log* logger =  iniciar_logger("master.log","MASTER_LOGGER", log_level_master);
	log_info(logger, "Hola! Soy un log");

    int server_fd = iniciar_servidor(PUERTO_ESCUCHA, logger);
    log_info(logger, "Servidor listo para recibir al cliente");
    esperar_cliente(server_fd, logger);

    return 0;
}
