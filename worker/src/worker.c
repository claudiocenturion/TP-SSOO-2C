#include <utils/servidor.h>
#include <utils/cliente.h>
#include "query_interpreter.h"
#include "enviar_worker.h"
#include "pcb_io.h"
#include "memoria.h"
#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <stdbool.h>
#include <semaphore.h>
#include <unistd.h>
#include "commons/log.h"
#include "commons/collections/list.h"
#include "commons/bitarray.h"

#define COLOR_RESET   "\033[0m"
#define COLOR_ROJO    "\033[1;31m"
#define COLOR_VERDE   "\033[1;32m"
#define COLOR_AMARILLO "\033[1;33m"
#define COLOR_AZUL    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CIAN    "\033[1;36m"

uint8_t PC = 0; 

bool detener_ejecucion = false;
pthread_mutex_t mutex_control = PTHREAD_MUTEX_INITIALIZER;

t_list* cola_pendiente;
pthread_mutex_t mutex_pending = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_pending;

typedef struct {
    int conexion_master;
    int conexion_storage;
    t_log* logger;
} hilos_args;

t_bitarray* bitarray_memoria;

void leer_archivo_query(PCB* query_ejecutar, t_log* logger, int conexion_master, int conexion_storage);
void ejecutar_instrucciones(probando* token, int conexion_storage);
void* hilo_escucha_master(void* arg);
void* hilo_ejecutor(void* arg);
void ciclo_worker(int conexion_master, int conexion_storage, t_log* logger);


void leer_archivo_query(PCB* query_ejecutar, t_log* logger, int conexion_master, int conexion_storage) {
    FILE* archivo = fopen(query_ejecutar->path_query, "r");
    if (!archivo) {
        log_error(logger, "No se pudo abrir el archivo %s", query_ejecutar->path_query);
        return;
    }

    log_info(logger, "El PC de la query es: %d", query_ejecutar->pc);

    char linea[512];
    int linea_actual = 0;

    // Restaurar el PC
    while (linea_actual < query_ejecutar->pc && fgets(linea, sizeof(linea), archivo) != NULL) {
        linea_actual++;
    }

    while (fgets(linea, sizeof(linea), archivo) != NULL) {

        pthread_mutex_lock(&mutex_control);
        bool stop = detener_ejecucion;
        pthread_mutex_unlock(&mutex_control);

        if (stop) {
            log_warning(logger, "Desalojo detectado durante la ejecución de %d", query_ejecutar->id);
            enviar_pcb(conexion_master, query_ejecutar, 99);
            fclose(archivo);
            free(query_ejecutar->path_query);
            free(query_ejecutar);

            pthread_mutex_lock(&mutex_control);
            detener_ejecucion = false;
            pthread_mutex_unlock(&mutex_control);
            return;
        }

        linea[strcspn(linea, "\r\n")] = '\0';

        probando* token = calloc(1, sizeof(probando));
        if (!token) {
            log_error(logger, "No se pudo reservar memoria para token");
            break;
        }

        token->instruccion = strtok(linea, " ");
        if (!token->instruccion) {
            free(token);
            continue;
        }

        // según la instrucción, parseamos los parámetros correctos
        if (strcmp(token->instruccion, "CREATE") == 0) {
            token->file_tag = strtok(NULL, " ");
        } 
        else if (strcmp(token->instruccion, "TRUNCATE") == 0) {
            token->file_tag = strtok(NULL, " ");
            char* tamanio_str = strtok(NULL, " ");
            token->tamanio = tamanio_str ? atoi(tamanio_str) : 0;
        } 
        else if (strcmp(token->instruccion, "WRITE") == 0) {
            token->file_tag = strtok(NULL, " ");
            token->direccion = strtok(NULL, " ");
            token->contenido = strtok(NULL, " ");
        } 
        else if (strcmp(token->instruccion, "READ") == 0) {
            token->file_tag = strtok(NULL, " ");
            token->direccion = strtok(NULL, " ");
            char* tamanio_str = strtok(NULL, " ");
            token->tamanio = tamanio_str ? atoi(tamanio_str) : 0;
        } 
        else if (strcmp(token->instruccion, "TAG") == 0) {
            token->file_tag = strtok(NULL, " ");
            token->file_tag_destino = strtok(NULL, " ");
        } 
        else if (strcmp(token->instruccion, "COMMIT") == 0 ||
                 strcmp(token->instruccion, "FLUSH") == 0 ||
                 strcmp(token->instruccion, "DELETE") == 0) {
            token->file_tag = strtok(NULL, " ");
        } 
        else if (strcmp(token->instruccion, "END") == 0) {
            // no tiene parámetros
        }

        // dividir file:tag
        token->file = NULL;
        token->tag = NULL;
        if (token->file_tag) {
            token->file = strtok(token->file_tag, ":");
            token->tag = strtok(NULL, ":");
        }

        printf("---- TOKEN PARSEADO ----\n");
        printf("instruccion: %s\n", token->instruccion);
        printf("file: %s\n", token->file);
        printf("tag: %s\n", token->tag);
        printf("direccion: %s\n", token->direccion);
        printf("contenido: %s\n", token->contenido);
        printf("tamanio: %u\n", token->tamanio);
        printf("file_tag_destino: %s\n", token->file_tag_destino);

        log_info(logger, "Ejecutando instrucción: %s", token->instruccion);

        ejecutar_instrucciones(token, conexion_storage);

        free(token);

        query_ejecutar->pc++;
        log_info(logger, COLOR_AMARILLO "PC: %d" COLOR_RESET, query_ejecutar->pc);

        usleep(1000000);
    }

    fclose(archivo);
    uint32_t op = 10;
    send(conexion_master, &op, sizeof(uint32_t), 0);
    log_info(logger, COLOR_VERDE "Query %d finalizada correctamente" COLOR_RESET, query_ejecutar->id);

    free(query_ejecutar->path_query);
    free(query_ejecutar);
}

void ejecutar_instrucciones(probando* token, int conexion_storage){
    if (!token || !token->instruccion) return;
printf("Ejecutando instrucción: %s\n", token->instruccion);
    if(strcmp(token->instruccion, "CREATE") == 0){
        uint32_t op_create = 7;
        //send(conexion_storage,&(op_create), sizeof(uint32_t), 0);
        enviar_instruccion(conexion_storage, token, 7);
        printf("Instrucción enviada: %s\n", token->instruccion);
    } else if(strcmp(token->instruccion, "TRUNCATE") == 0){
        uint32_t op_create = 8;
        //send(conexion_storage,&(op_create), sizeof(uint32_t), 0);
        enviar_instruccion(conexion_storage, token, 8);
    } else if(strcmp(token->instruccion, "WRITE") == 0){
        uint32_t op_create = 9;
        //send(conexion_storage,&(op_create), sizeof(uint32_t), 0);
        enviar_instruccion(conexion_storage, token, 9);
    } else if(strcmp(token->instruccion, "READ") == 0){
        uint32_t op_create = 10;
        //send(conexion_storage,&(op_create), sizeof(uint32_t), 0);
        enviar_instruccion(conexion_storage, token, 10);
    } else if(strcmp(token->instruccion, "TAG") == 0){
        uint32_t op_create = 11;
        //send(conexion_storage,&(op_create), sizeof(uint32_t), 0);
        enviar_instruccion(conexion_storage, token, 11);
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
            case DESALOJO: 
                log_warning(logger, "Recibí señal de DESALOJO del master");
                
                pthread_mutex_lock(&mutex_control);
                detener_ejecucion = true;
                pthread_mutex_unlock(&mutex_control);
                break;

            case QUERY_PATH2: {
                PCB* pcb = recibir_pcb(conexion_master);
                if (!pcb) {
                    log_error(logger, "recibir_pcb devolvió NULL");
                    break;
                }
                if(pcb->tabla_de_paginas == NULL){
                    pcb->tabla_de_paginas = list_create();
                }
                pthread_mutex_lock(&mutex_pending);
                list_add(cola_pendiente, pcb);
                pthread_mutex_unlock(&mutex_pending);
                sem_post(&sem_pending);
                log_info(logger, "Nueva QUERY %d recibida y en la cola: %s", pcb->id, pcb->path_query);
                break;
            }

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
        PCB* pcb = (PCB*)list_remove(cola_pendiente, 0);
        pthread_mutex_unlock(&mutex_pending);

        if (!pcb) continue;

        pthread_mutex_lock(&mutex_control);
        detener_ejecucion = false; 
        pthread_mutex_unlock(&mutex_control);

        log_info(logger,COLOR_MAGENTA "Ejecutando query %d: %s" COLOR_RESET, pcb->id, pcb->path_query);
        leer_archivo_query(pcb, logger, conexion_master, conexion_storage);

        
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
    
    pthread_mutex_lock(&mutex_pending);
    list_destroy_and_destroy_elements(cola_pendiente, (void(*)(void*))free);
    pthread_mutex_unlock(&mutex_pending);
}

int main(int argc, char* argv[]) {
    t_config* config;
    char* PUERTO_MASTER;
    char* IP_MASTER;
    char * LOG_LEVEL;
    char* PUERTO_STORAGE;
    char* IP_STORAGE;
    int TAM_MEMORIA = 0;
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
    TAM_MEMORIA = config_get_int_value(config, "TAM_MEMORIA");
    int levelWorker = level_del_log(LOG_LEVEL);

    t_log* logger =  iniciar_logger("worker.log","WORKER_LOGGER", levelWorker);
    log_info(logger, "Hola! Soy un log");

    *conexion_master = crear_conexion(IP_MASTER, PUERTO_MASTER);
    *conexion_storage = crear_conexion(IP_STORAGE, PUERTO_STORAGE);
    
    int32_t handshake = WORKER;
    send(*conexion_master, &handshake, sizeof(int32_t), 0);
    
    int32_t result;
    recv(*conexion_master, &result, sizeof(int32_t), MSG_WAITALL);
    if (result == 0) log_info(logger, "Handshake OK");
    else log_error(logger, "Handshake ERROR");
    enviar_identificador(*conexion_master, id_worker);

    send(*conexion_storage, &handshake, sizeof(int32_t), 0);
    recv(*conexion_storage, &result, sizeof(int32_t), MSG_WAITALL);
    if (result == 0) log_info(logger, "Handshake OK");
    else log_error(logger, "Handshake ERROR");

    uint32_t BLOCK_SIZE = recibir_tamanio_bloque(*conexion_storage);
   

    CANT_MARCOS = TAM_MEMORIA / BLOCK_SIZE;

    t_memoria* memoria = inicializar_memoria(TAM_MEMORIA, BLOCK_SIZE, logger);

    int marco_libre = buscar_marco_libre(memoria->bitarray_memoria, logger);
    if(marco_libre == -1){
        log_error(logger, "No hay marcos libres");
        return -1;
    }
    log_info(logger, "Marco libre: %d", marco_libre);

    enviar_identificador(*conexion_storage, id_worker);
    
    paquete(*conexion_master);
    paquete(*conexion_storage);

    ciclo_worker(*conexion_master, *conexion_storage, logger);

    t_list* lista_conexiones = list_create();
    list_add(lista_conexiones, conexion_master);
    list_add(lista_conexiones, conexion_storage);

    terminar_programa(lista_conexiones, logger, config);

    return 0;
}
