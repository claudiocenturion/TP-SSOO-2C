#include <utils/servidor.h>
#include <utils/cliente.h>
#include "query_interpreter.h"
#include "enviar_worker.h"
#include "pcb_io.h"
    
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>
#include <semaphore.h>
#include <unistd.h>
#include "commons/log.h"
#include "commons/collections/list.h"

uint8_t PC = 0;// PENSAR COMO HACER PARA RESETEAR ESTE PC CADA VEZ QUE SE DESALOJE Y TERMINA UNA QUERY

bool detener_ejecucion = false;
pthread_mutex_t mutex_control = PTHREAD_MUTEX_INITIALIZER;

t_list* cola_pendiente;
pthread_mutex_t mutex_pending = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_pending;

/*typedef struct {
    char* path;
    uint8_t id_query;
} query_pendiente;*/

typedef struct {
    int conexion_master;
    int conexion_storage;
    t_log* logger;
} hilos_args;

void leer_archivo_query(PCB* query_ejecutar, t_log* logger, int conexion_master, int conexion_storage) {
    FILE* archivo = fopen(query_ejecutar->path_query, "r");
    if (!archivo) {
        log_error(logger, "No se pudo abrir el archivo %s", query_ejecutar->path_query);
        return;
    }
    log_info(logger, "El PC de la query es: %d", query_ejecutar->pc);
    char linea[256];
    int linea_actual = 0;
    while (linea_actual < query_ejecutar->pc && fgets(linea, sizeof(linea), archivo) != NULL) {
        linea_actual++;
    }
    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        pthread_mutex_lock(&mutex_control);
        bool stop = detener_ejecucion;
        pthread_mutex_unlock(&mutex_control);

        if (stop) {
            log_warning(logger, "Desalojo detectado durante la ejecución de %d", query_ejecutar->id);
            
            //enviar_pcb(conexion_master, query_ejecutar, op);
            //uint32_t op_desalojado = 99;
            //enviar_pcb(conexion_master, query_ejecutar, op_desalojado);
            //guardar_pcb(query_ejecutar->id_query,query_ejecutar->path, query_ejecutar->pc);
            //enviar pcb al master
            
            fclose(archivo);
            return;
        }

        probando * token = malloc(sizeof(probando));
        linea[strcspn(linea, "\r\n")] = '\0'; //\0CREATE MATERIAS:BASE\0
        if (!token) return;
        token->instruccion = strtok(linea, " ");
        token->file_tag = strtok(NULL, " "); //strtok() recuerda internamente dónde se quedó la última vez que lo llamamos. Por lo tanto, se llama a NULL en los siguientes llamados. (si pusieramos strtok(linea, " ") vuelve a comenzar por el comienzo de la linea)     
        token->direccion= strtok(NULL, " ");     
        token->contenido= strtok(NULL, " ");      
        
        token->file = strtok(token->file_tag, ":");
        token->tag = strtok(NULL, ":");

        log_info(logger, "Ejecutando instrucción: %s", token->instruccion);
        printf("Instrucción: %s\n", token->instruccion);
        printf("File: %s\n", token->file);
        printf("Tag: %s\n", token->tag);
        printf("Dirección: %s\n",token->direccion);
        printf("Contenido: %s\n\n",token->contenido);

        ejecutar_instrucciones(token, conexion_storage);
        
        free(token);
        query_ejecutar->pc = query_ejecutar->pc + 1;
        log_info(logger, "PC: %d", query_ejecutar->pc);
        usleep(1000000);
    }

    fclose(archivo);
    uint32_t op = 10;
    send(conexion_master, &op, sizeof(uint32_t), 0);
    log_info(logger, "Query %d finalizada correctamente", query_ejecutar->id);
    //free(query_ejecutar->path_query);
    free(query_ejecutar);
}

void ejecutar_instrucciones(probando* token, int conexion_storage){


    if(strcmp(token->instruccion, "CREATE") == 0){
        uint32_t op_create = 7;
        send(conexion_storage,&(op_create), sizeof(uint32_t), 0);

        enviar_mensaje_storage_instruccion(7, token->file, conexion_storage);
    }

    if(strcmp(token->instruccion, "TRUNCATE") == 0){
        uint32_t op_create = 8;
        send(conexion_storage,&(op_create), sizeof(uint32_t), 0);

        enviar_mensaje_storage_instruccion(8, token->file, conexion_storage);
    }

    if(strcmp(token->instruccion, "WRITE") == 0){
        uint32_t op_create = 9;
        send(conexion_storage,&(op_create), sizeof(uint32_t), 0);

        enviar_mensaje_storage_instruccion(9, token->file, conexion_storage);
    }   

    if(strcmp(token->instruccion, "READ") == 0){
        uint32_t op_create = 10;
        send(conexion_storage,&(op_create), sizeof(uint32_t), 0);

        enviar_mensaje_storage_instruccion(10, token->file, conexion_storage);
    }

    if(strcmp(token->instruccion, "TAG") == 0){
        uint32_t op_create = 11;
        send(conexion_storage,&(op_create), sizeof(uint32_t), 0);

        enviar_mensaje_storage_instruccion(11, token->file, conexion_storage);
    }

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

                pthread_mutex_lock(&mutex_pending);
                PCB* pcb_desalojada = (PCB*)list_remove(cola_pendiente, 0);
                enviar_pcb(conexion_master, pcb_desalojada, 99);
                pthread_mutex_unlock(&mutex_pending);
                
                break;

            case QUERY_PATH2:
                PCB* pcb = recibir_pcb(conexion_master);
                
                pthread_mutex_lock(&mutex_pending);
                list_add(cola_pendiente, pcb);
                pthread_mutex_unlock(&mutex_pending);
                sem_post(&sem_pending);
                log_info(logger, "Nueva QUERY %d recibida y en la cola: %s", pcb->id, pcb->path_query);
                break;
           

            default:
                log_warning(logger, "Código desconocido recibido: %d", codigo);
                break;
        }
    }

    return NULL;
}


void* hilo_ejecutor(void* arg) {
    hilos_args* args = (hilos_args*) arg;
    int conexion_master = args->conexion_master;
    int conexion_storage = args->conexion_storage;
    t_log* logger = args->logger;

    while (1) {
        sem_wait(&sem_pending);

        pthread_mutex_lock(&mutex_pending);
        PCB* pcb = (PCB*)list_get(cola_pendiente, 0);
        pthread_mutex_unlock(&mutex_pending);

        if (!pcb) continue;

        pthread_mutex_lock(&mutex_control);
        detener_ejecucion = false; 
        pthread_mutex_unlock(&mutex_control);

        log_info(logger, "Ejecutando query %d: %s", pcb->id, pcb->path_query);
        leer_archivo_query(pcb, logger, conexion_master, conexion_storage);

        //free(pcb->path_query);
        //free(pcb);
    }
    return NULL;
}


void ciclo_worker(int conexion_master, int conexion_storage, t_log* logger) {
    cola_pendiente = list_create();
    sem_init(&sem_pending, 0, 0);

    hilos_args args = {conexion_master, conexion_storage, logger};

    pthread_t hilo_recv, hilo_exec;
    pthread_create(&hilo_recv, NULL, hilo_escucha_master, &args);
    pthread_create(&hilo_exec, NULL, hilo_ejecutor, &args);

    pthread_join(hilo_recv, NULL);
    pthread_join(hilo_exec, NULL);

    sem_destroy(&sem_pending);
    list_destroy_and_destroy_elements(cola_pendiente, free);
}

/*void leer_archivo_query(const char* path, t_log* logger, int conexion_master, uint8_t id_query) {
    FILE* archivo = fopen(path, "r");
    if (!archivo) {
        log_error(logger, "No se pudo abrir el archivo %s", path);
        return;
    }

    char linea[256];
    while (fgets(linea, sizeof(linea), archivo) != NULL) {
        pthread_mutex_lock(&mutex_control);
        bool stop = detener_ejecucion;
        pthread_mutex_unlock(&mutex_control);

        if (stop) {
            log_warning(logger, "Desalojo detectado durante la ejecución de %d", id_query);
            uint32_t op = 10; // QUERY_DESALOJADA
            send(conexion_master, &op, sizeof(uint32_t), 0);
            //guardar la pcb
            fclose(archivo);
            return;
        }

        linea[strcspn(linea, "\r\n")] = '\0';
        log_info(logger, "Ejecutando instrucción: %s", linea);
        usleep(1000000);
    }

    fclose(archivo);
    uint32_t op = 10;//QUERY_TERMINADA;  QUERY_FINISH
    send(conexion_master, &op, sizeof(uint32_t), 0);
    log_info(logger, "Query %d finalizada correctamente", id_query);
}*/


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

    int CANT_MARCOS;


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
    uint32_t BLOCK_SIZE = recibir_tamanio_bloque(*conexion_storage);


    CANT_MARCOS = TAM_MEMORIA / BLOCK_SIZE;
    void* memoria_interna = malloc(TAM_MEMORIA);

    
    
    log_info(logger, "Tamaño de bloque recibido de STORAGE: %d", BLOCK_SIZE);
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
    

    ciclo_worker(*conexion_master, *conexion_storage, logger);

    t_list* lista_conexiones = list_create();

    list_add(lista_conexiones, conexion_master);
    list_add(lista_conexiones, conexion_storage);


    terminar_programa(lista_conexiones, logger, config);
    //terminar_programa(*conexion_storage, logger, config);


    return 0;
}
