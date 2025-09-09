#include <utils/servidor.h>
#include <utils/cliente.h>

int main(int argc, char* argv[]) {
    t_config* config;
    char* PUERTO_MASTER;
    char* IP_MASTER;
    char * LOG_LEVEL;
    int conexionWorker;
    char* archivo_config = argv[1];
    uint16_t id_worker = atoi(argv[2]);

    config = iniciar_config(archivo_config);

    IP_MASTER = config_get_string_value(config, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value(config, "PUERTO_MASTER");
    LOG_LEVEL = config_get_string_value(config, "LOG_LEVEL");
    
    int levelWorker = level_del_log(LOG_LEVEL);

    t_log* logger =  iniciar_logger("worker.log","WORKER_LOGGER", levelWorker);
	log_info(logger, "Hola! Soy un log");

    conexionWorker = crear_conexion(IP_MASTER, PUERTO_MASTER);

    paquete(conexionWorker);
    terminar_programa(conexionWorker, logger, config);
    return 0;
}
