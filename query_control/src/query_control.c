#include <stdint.h>
#include <utils/cliente.h>
#include "envios_querys.h"
#include <utils/servidor.h>

char* nombre_error(uint8_t code) {
    switch (code) {
        case WORKER_DESCONECTADO: return "Worker desconectado durante ejecucion";
        case FS_ERR_FILETAG_INEXISTENTE: return "File/Tag inexistente";
        case FS_ERR_FILETAG_PREEXISTE: return "File/Tag preexistente";
        case FS_ERR_ESPACIO_INSUFICIENTE: return "Espacio insuficiente";
        case FS_ERR_ESCRITURA_NO_PERMITIDA: return "Escritura no permitida (COMMITED)";
        case FS_ERR_FUERA_DE_LIMITE: return "Lectura/Escritura fuera de limite";
        case FS_ERR_LECTURA_NO_PERMITIDA: return "Lectura no permitida";
        default: return "Error desconocido";
    }
}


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
  
    int32_t cod_op = QUERY;  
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

    while(1){
        t_list* lista = NULL;
        int cod_op = recibir_operacion(conexion);
        if(cod_op == 0){
            lista = recibir_paquete(conexion);
            char* contenido = list_get(lista, 0);
            char* file = list_get(lista, 1);
            char* tag = list_get(lista, 2);
            log_info(logger, "Lectura realizada: File <%s:%s>, contenido: <%s>", file, tag, contenido);
            free(contenido);
            free(file);
            free(tag);
            //log_info(logger, "Contenido leido: %s", contenido);
            //free(contenido);
        }
        if(cod_op == 25){
            log_info(logger, "Query Finalizada - Exitosamente");
            break;

        }
        if (cod_op == 100) {
            uint8_t error_code = 0;
            int r = recv(conexion, &error_code, sizeof(uint8_t), MSG_WAITALL);
            if (r != sizeof(uint8_t)) {
                log_error(logger, "Query Finalizada - Error (no pude recibir error_code)");
            } else {
                log_error(logger, "Query Finalizada - Error: (%d) %s", error_code, nombre_error(error_code));
            }
            break;
        }
        if(cod_op == -1){
            log_error(logger, "Error al recibir operacion");
            break;
        }
    }

    close(conexion);
    config_destroy(config);

    log_destroy(logger);
    return 0;
}

