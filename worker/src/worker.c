#include <utils/servidor.h>
#include <utils/cliente.h>
#include "query_interpreter.h"
#include "enviar_worker.h"

uint8_t PC = 0;// PENSAR COMO HACER PARA RESETEAR ESTE PC CADA VEZ QUE SE DESALOJE Y TERMINA UNA QUERY

void ciclo_worker(int conexion_master, t_log* logger) {
    while (1) {
        int op_code;
        PCB* pcb = recibir_pcb(conexion_master, &op_code);
        if (pcb == NULL) {
            log_error(logger, "Error al recibir PCB o conexión cerrada.");
            break;
        }
        // Mantener el comportamiento: loguear path e id de la query
        log_info(logger, "Path recibido de QUERY: %s", pcb->path_query);
        log_info(logger, "El id de QUERY es: %d", pcb->id);

        // Simular ejecución de la query
        // Construir estructura query esperada por el intérprete a partir del PCB
        query query_local;
        query_local.id_query = pcb->id;
        query_local.path_query = pcb->path_query;
        query_local.pc = pcb->pc;

        leer_archivo_query(&query_local); // Simulación/ejecución usando la misma interfaz existente
        usleep(7000000); // Simula ejecución (7 segundos)

        // Avisar al master que terminó
        uint32_t query_finish = 8; // Usá el mismo valor que espera el master
        send(conexion_master, &query_finish, sizeof(uint32_t), 0);
        
        // Liberar memoria del PCB recibido (path_query ya usado por query_local)
        free(query_local.path_query);
        free(pcb);
    }
}
int main(int argc, char* argv[]) {
    t_config* config;
    char* PUERTO_MASTER;
    char* IP_MASTER;
    char * LOG_LEVEL;
    char* PUERTO_STORAGE;
    char* IP_STORAGE;
    int TAM_MEMORIA;
    int RETARDO_MEMORIA;
    char* ALGORITMO_REEMPLAZO;
    char* PATH_SCRIPTS;


    int *conexion_master = malloc(sizeof(int));
    int *conexion_storage = malloc(sizeof(int));


    char* archivo_config = argv[1];
    uint16_t id_worker = atoi(argv[2]);

    config = iniciar_config(archivo_config);

    IP_MASTER = config_get_string_value(config, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value(config, "PUERTO_MASTER");
    LOG_LEVEL = config_get_string_value(config, "LOG_LEVEL");
    IP_STORAGE = config_get_string_value(config, "IP_STORAGE");
    PUERTO_STORAGE = config_get_string_value(config, "PUERTO_STORAGE");

    int levelWorker = level_del_log(LOG_LEVEL);

    t_log* logger =  iniciar_logger("worker.log","WORKER_LOGGER", levelWorker);
	log_info(logger, "Hola! Soy un log");

    *conexion_master = crear_conexion(IP_MASTER, PUERTO_MASTER);

    *conexion_storage = crear_conexion(IP_STORAGE, PUERTO_STORAGE);
    
    int32_t handshake = WORKER;


    send(*conexion_master, &handshake, sizeof(int32_t), 0);
    
    int32_t result;
    recv(*conexion_master, &result, sizeof(int32_t), MSG_WAITALL);

     if (result == 0) {
        log_info(logger, "Handshake OK");
    } else {
        log_error(logger, "Handshake ERROR");
    }
    enviar_identificador(*conexion_master, id_worker);
    //HANDSHAKE PARA STORAGE
    send(*conexion_storage, &handshake, sizeof(int32_t), 0);
    recv(*conexion_storage, &result, sizeof(int32_t), MSG_WAITALL);
    

    if (result == 0) {
        log_info(logger, "Handshake OK");
    } else {
        log_error(logger, "Handshake ERROR");
    }
    uint32_t block_size = recibir_tamanio_bloque(*conexion_storage);
    log_info(logger, "Tamaño de bloque recibido de STORAGE: %d", block_size);
    enviar_identificador(*conexion_storage, id_worker);
    
    paquete(*conexion_master);
    paquete(*conexion_storage);

    //int size;
    //char* path = recibir_buffer(&size, *conexion_master);//RECIBIR PATH

    //log_info(logger, "Path recibido de QUERY: %s", path);
    //uint8_t id_query;
    //recv(*conexion_master, &id_query, sizeof(uint8_t), MSG_WAITALL);//RECIBIR ID_QUERY
    //log_info(logger, "El id de QUERY es: %d", id_query);

    //query* query = malloc(sizeof(query));
    //query->id_query=id_query;
    //query->path_query= path;

    //leer_archivo_query(query->path_query);
    //uint32_t query_finish=8;
    

    ciclo_worker(*conexion_master, logger);

    t_list* lista_conexiones = list_create();

    list_add(lista_conexiones, conexion_master);
    list_add(lista_conexiones, conexion_storage);


    terminar_programa(lista_conexiones, logger, config);
    //terminar_programa(*conexion_storage, logger, config);


    return 0;
}
