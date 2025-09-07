#include <stdint.h>
#include <utils/cliente.h>

int main(int argc, char* argv[]){

    int conexion;
	char* IP_MASTER;
	char* PUERTO_MASTER;
	char* LOG_LEVEL;

    t_config* config;
	

    char* archivo_config = argv[1];
    char* archivo_query = argv[2];
    uint16_t prioridad = atoi(argv[3]);

    config = iniciar_config(archivo_config);

    

    IP_MASTER = config_get_string_value (config, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value (config, "PUERTO_MASTER");
    LOG_LEVEL = config_get_string_value (config, "LOG_LEVEL");
    
    int level2 = level_del_log(LOG_LEVEL);


    t_log* logger =  iniciar_logger("query.log","QUERY_LOGGER", level2);
	log_info(logger, "Hola! Soy un log");

    conexion = crear_conexion(IP_MASTER, PUERTO_MASTER);
  
    
    paquete(conexion);

    

    terminar_programa(conexion, logger, config);
    
    return 0;
}

