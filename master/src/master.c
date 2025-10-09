#include "comunicaciones.h"
#include "master.h"



// Definiciones de las variables globales declaradas en master.h
char* TIEMPO_AGING;
char* ALGORITMO_PLANIFICACION;
int PUERTO_ESCUCHA;
char* LOG_LEVEL;
t_log* logger;
t_config* config;

int main(int argc, char* argv[]) {
    char* archivo_config = argv[1];
    config = iniciar_config(archivo_config);

    TIEMPO_AGING = config_get_string_value (config, "TIEMPO_AGING");
    ALGORITMO_PLANIFICACION = config_get_string_value (config, "ALGORITMO_PLANIFICACION");
    PUERTO_ESCUCHA= config_get_int_value (config, "PUERTO_ESCUCHA");
    LOG_LEVEL = config_get_string_value (config, "LOG_LEVEL");

    int log_level_master = level_del_log(LOG_LEVEL);

    logger =  iniciar_logger("master.log","MASTER_LOGGER", log_level_master);
    log_info(logger, "Hola! Soy un log");

    int server_fd = iniciar_servidor(PUERTO_ESCUCHA, logger);
    log_info(logger, "Servidor listo para recibir al cliente");
    esperar_cliente(server_fd, logger);

    return 0;
}
