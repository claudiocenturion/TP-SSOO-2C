#include <stdint.h>
#include <utils/cliente.h>
#include "envios_querys.h"



int main(int argc, char* argv[]){

    int conexion;
	char* IP_MASTER;
	char* PUERTO_MASTER;
	char* LOG_LEVEL;

    t_config* config;
	

    char* archivo_config = argv[1];
    char* archivo_query = argv[2];
    uint8_t prioridad = atoi(argv[3]);

    config = iniciar_config(archivo_config);

    

    IP_MASTER = config_get_string_value (config, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value (config, "PUERTO_MASTER");
    LOG_LEVEL = config_get_string_value (config, "LOG_LEVEL");
    
    int level2 = level_del_log(LOG_LEVEL);


    t_log* logger =  iniciar_logger("query.log","QUERY_LOGGER", level2);
	log_info(logger, "Hola! Soy un log");

    conexion = crear_conexion(IP_MASTER, PUERTO_MASTER);
  
    int32_t cod_op = QUERY;   // 2
    //int32_t handshake = 2;

    // primero mando el código de operación
    //send(conexion, &cod_op, sizeof(int32_t), 0);
    send(conexion, &cod_op, sizeof(int32_t), 0);
    int32_t result;
    recv(conexion, &result, sizeof(int32_t), MSG_WAITALL);
    
    if (result == 0) {
        log_info(logger, "Handshake OK");
    } else {
        log_error(logger, "Handshake ERROR");
    }
    
    log_info(logger,"Conexión al Master exitosa. IP: <%s>, Puerto: <%s>",IP_MASTER,PUERTO_MASTER);
    enviar_path_prioridad(conexion,archivo_query, prioridad, logger);

    //while(1){}

    close(conexion);
    log_destroy(logger);
    config_destroy(config);
    log_info(logger,"Query Finalizada - <MOTIVO>");
    return 0;
}

