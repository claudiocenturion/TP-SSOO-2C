#include <utils/servidor.h>
#include <utils/cliente.h>
#include "query_interpreter.h"
#include "enviar_worker.h"

#define MAX_LINE 256
uint8_t PC = 0;// PENSAR COMO HACER PARA RESETEAR ESTE PC CADA VEZ QUE SE DESALOJE Y TERMINA UNA QUERY

static int realizar_handshake(int conexion, t_log* logger, int32_t codigo_handshake) {
    send(conexion, &codigo_handshake, sizeof(int32_t), 0);
    int32_t result;
    recv(conexion, &result, sizeof(int32_t), MSG_WAITALL);
    if (result == 0) {
        log_info(logger, "Handshake OK");
        return 0;
    } else {
        log_error(logger, "Handshake ERROR");
        return -1;
    }
}

static int handshake_master(int conexion_master, t_log* logger, uint16_t id_worker) {
    int32_t handshake = WORKER;
    if (realizar_handshake(conexion_master, logger, handshake) != 0) return -1;
    enviar_identificador(conexion_master, id_worker);
    return 0;
}

static int handshake_storage(int conexion_storage, t_log* logger, uint16_t id_worker, uint32_t* out_block_size) {
    int32_t handshake = WORKER;
    if (realizar_handshake(conexion_storage, logger, handshake) != 0) return -1;
    uint32_t block_size = recibir_tamanio_bloque(conexion_storage);
    log_info(logger, "Tamaño de bloque recibido de STORAGE: %d", block_size);
    enviar_identificador(conexion_storage, id_worker);
    if (out_block_size) *out_block_size = block_size;
    return 0;
}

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

    if (handshake_master(*conexion_master, logger, id_worker) != 0) {
        // si falla handshake, continuar para mostrar error coherente con lo existente
    }
    uint32_t block_size;
    if (handshake_storage(*conexion_storage, logger, id_worker, &block_size) != 0) {
        // idem
    }
    
    paquete(*conexion_master);
    paquete(*conexion_storage);
    
    ciclo_worker(*conexion_master, logger);

    t_list* lista_conexiones = list_create();

    list_add(lista_conexiones, conexion_master);
    list_add(lista_conexiones, conexion_storage);


    terminar_programa(lista_conexiones, logger, config);
    //terminar_programa(*conexion_storage, logger, config);


    return 0;
}
