#include <utils/servidor.h>
#include <utils/cliente.h>
#include "query_interpreter.h"
#include "enviar_worker.h"
#include <pthread.h>
#include <semaphore.h>

#define MAX_LINE 256
uint8_t PC = 0;// PENSAR COMO HACER PARA RESETEAR ESTE PC CADA VEZ QUE SE DESALOJE Y TERMINA UNA QUERY

bool detener_ejecucion = false;
t_list* cola_pendiente;

sem_t sem_pending;
pthread_mutex_t mutex_control = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_pending = PTHREAD_MUTEX_INITIALIZER;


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


void* hilo_escucha_master(void* arg) {
    hilos_args* args = (hilos_args*) arg;
    int conexion_master = args->conexion_master;
    t_log* logger = args->logger;
    
    while (1) {
        uint32_t codigo;
        int recv_bytes = recv(conexion_master, &codigo, sizeof(uint32_t), MSG_WAITALL);
        if (recv_bytes <= 0) {
            log_error(logger, "Desconectado del master o error en recv");
            break;
        }
        
        
        switch (codigo) {
            case DESALOJO: // DESALOJO
                log_warning(logger, "Recibí señal de DESALOJO del master");
                pthread_mutex_lock(&mutex_control);
                detener_ejecucion = true;
                pthread_mutex_unlock(&mutex_control);
                break;

            case QUERY: // NUEVA QUERY
                int op_code;
                PCB* pcb = recibir_pcb(conexion_master, &op_code);
                log_info(logger, "Nueva QUERY %d recibida: %s", pcb->id, pcb->path_query);
                pthread_mutex_lock(&mutex_pending);
                list_add(cola_pendiente, pcb);
                pthread_mutex_unlock(&mutex_pending);
                sem_post(&sem_pending);
                break;

            default:
                log_warning(logger, "Código desconocido recibido: %d", op_code);
                break;
        }
    }
    return NULL;
}

void* hilo_ejecutor(void* arg) {
    hilos_args* args = (hilos_args*) arg;
    int conexion_master = args->conexion_master;
    t_log* logger = args->logger;

    while (1) {
        sem_wait(&sem_pending);

        pthread_mutex_lock(&mutex_pending);
        PCB* pcb = list_remove(cola_pendiente, 0);
        pthread_mutex_unlock(&mutex_pending);

        if (!pcb) continue;

        pthread_mutex_lock(&mutex_control);
        detener_ejecucion = false; 
        pthread_mutex_unlock(&mutex_control);

        log_info(logger, "Ejecutando query %d: %s", pcb->id, pcb->path_query);
        leer_archivo_query(pcb, logger, conexion_master);

        // Avisar al master que terminó
        uint32_t query_finish = 8; // QUERY_FINISH
        send(conexion_master, &query_finish, sizeof(uint32_t), 0);
        log_info(logger, "Query %d finalizada correctamente", pcb->id);
        
        free(pcb->path_query);
        free(pcb);
    }
    return NULL;
}

void ciclo_worker(int conexion_master, t_log* logger) {
    cola_pendiente = list_create();
    sem_init(&sem_pending, 0, 0);

    hilos_args args = {conexion_master, logger};

    pthread_t hilo_recv, hilo_exec;
    pthread_create(&hilo_recv, NULL, hilo_escucha_master, &args);
    pthread_create(&hilo_exec, NULL, hilo_ejecutor, &args);

    pthread_join(hilo_recv, NULL);
    pthread_join(hilo_exec, NULL);

    sem_destroy(&sem_pending);
    list_destroy_and_destroy_elements(cola_pendiente, free);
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
