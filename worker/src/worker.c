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
#include "commons/string.h"
#include "errores_storage.h"
#define COLOR_RESET "\033[0m"
#define COLOR_ROJO "\033[1;31m"
#define COLOR_VERDE "\033[1;32m"
#define COLOR_AMARILLO "\033[1;33m"
#define COLOR_AZUL "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CIAN "\033[1;36m"
#define WORKER_FS_ERROR 150

t_memoria *memoria;
t_marco *tabla_de_marcos;
t_list *lista_de_tabla_de_paginas;

// Variables globales de configuración
t_config *config;
char *PUERTO_MASTER;
char *IP_MASTER;
char *LOG_LEVEL;
char *PUERTO_STORAGE;
char *IP_STORAGE;
int TAM_MEMORIA = 0;
int RETARDO_MEMORIA;
char *ALGORITMO_REEMPLAZO;
char *PATH_SCRIPTS;
int CANT_MARCOS;
uint32_t TAM_BLOCK;
uint16_t PC = 0;

extern t_list *lista_lru;
int fd_storage=0;
int fd_master=0;

bool detener_ejecucion = false;

bool desalojo_error = false;
pthread_mutex_t mutex_control = PTHREAD_MUTEX_INITIALIZER;

t_list *cola_pendiente;
pthread_mutex_t mutex_pending = PTHREAD_MUTEX_INITIALIZER;
sem_t sem_pending;

typedef struct{
    int conexion_master;
    int conexion_storage;
    t_log *logger;
} hilos_args;

t_bitarray *bitarray_memoria;


void leer_archivo_query(PCB *query_ejecutar, t_log *logger, int conexion_master, int conexion_storage);
void *hilo_escucha_master(void *arg);
void *hilo_ejecutor(void *arg);
void ciclo_worker(int conexion_master, int conexion_storage, t_log *logger);
void inicializar_configuracion(t_config *config_file);
void ejecutar_instrucciones(probando *token, int conexion_storage, int conexion_master, PCB *pcb, t_log *logger);


void flush_por_desalojo(PCB *pcb, int conexion_storage, t_log *logger){
    log_info(logger, COLOR_ROJO "INICIANDO FLUSH POR DESALOJO de Query %d" COLOR_RESET, pcb->id);
    for (int i = 0; i < list_size(lista_de_tabla_de_paginas); i++){
        t_tabla *tabla = list_get(lista_de_tabla_de_paginas, i);
        if (tabla->query_id != pcb->id){
            continue;
        }
        log_info(logger, "Flush de File:Tag = %s:%s (Query %d)", tabla->file, tabla->tag, pcb->id);
        for (int j = 0; j < list_size(tabla->tabla_de_paginas); j++){
            t_pagina *pagina = list_get(tabla->tabla_de_paginas, j);
            if (pagina->modificado){
                log_info(logger, COLOR_MAGENTA "Flush página %d → marco %d (modificado)" COLOR_RESET, pagina->nro_pagina, pagina->nro_marco);
                uint8_t operacion = 66;
                char *file_tag = string_from_format("%s:%s", tabla->file, tabla->tag);
                enviar_pagina_al_storage(conexion_storage, tabla->file, tabla->tag, pagina->nro_pagina,
                                         memoria->memoria_interna + pagina->nro_marco * TAM_BLOCK,
                                         TAM_BLOCK, operacion);
                free(file_tag);
                t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
                pagina->modificado = false;
            }
        }
    }
    log_info(logger, COLOR_VERDE "FLUSH POR DESALOJO COMPLETADO para Query %d" COLOR_RESET, pcb->id);
}

void leer_archivo_query(PCB *query_ejecutar, t_log *logger, int conexion_master, int conexion_storage){
    FILE *archivo = fopen(query_ejecutar->path_query, "r");
    if (!archivo){
        log_error(logger, "No se pudo abrir el archivo %s", query_ejecutar->path_query);
        return;
    }

    log_info(logger, "El PC de la query es: %d", query_ejecutar->pc);

    char linea[512];
    int linea_actual = 0;
    // Restaurar el PC
    while (linea_actual < query_ejecutar->pc && fgets(linea, sizeof(linea), archivo) != NULL){
        linea_actual++;
    }

    while (fgets(linea, sizeof(linea), archivo) != NULL){

        pthread_mutex_lock(&mutex_control);
        bool stop = detener_ejecucion;
        bool stop_error = desalojo_error;
        pthread_mutex_unlock(&mutex_control);

        if (stop){
            log_warning(logger, "## Query <%d>: Desalojada por pedido del Master",query_ejecutar->id);
            if(stop_error==false)flush_por_desalojo(query_ejecutar, conexion_storage, logger);
            enviar_pcb(conexion_master, query_ejecutar, 99);
            fclose(archivo);
            free(query_ejecutar->path_query);
            free(query_ejecutar);
            pthread_mutex_lock(&mutex_control);
            detener_ejecucion = false;
            desalojo_error = false;
            pthread_mutex_unlock(&mutex_control);
            return;
        }

        linea[strcspn(linea, "\r\n")] = '\0';

        probando *token = calloc(1, sizeof(probando));
        if (!token){
            log_error(logger, "No se pudo reservar memoria para token");
            break;
        }

        token->instruccion = strtok(linea, " ");
        if (!token->instruccion){
            free(token);
            continue;
        }

        // según la instrucción, parseamos los parámetros correctos
        if (strcmp(token->instruccion, "CREATE") == 0){
            log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query_ejecutar->id, query_ejecutar->pc, token->instruccion);
            token->file_tag = strtok(NULL, " ");
        }
        else if (strcmp(token->instruccion, "TRUNCATE") == 0){
            log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query_ejecutar->id, query_ejecutar->pc, token->instruccion);
            token->file_tag = strtok(NULL, " ");
            char *tamanio_str = strtok(NULL, " ");
            token->tamanio = tamanio_str ? atoi(tamanio_str) : 0;
        }
        else if (strcmp(token->instruccion, "WRITE") == 0){
            log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query_ejecutar->id, query_ejecutar->pc, token->instruccion);
            token->file_tag = strtok(NULL, " ");
            token->direccion = strtok(NULL, " ");
            token->contenido = strtok(NULL, " ");
        }
        else if (strcmp(token->instruccion, "READ") == 0){
            log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query_ejecutar->id, query_ejecutar->pc, token->instruccion);
            token->file_tag = strtok(NULL, " ");
            token->direccion = strtok(NULL, " ");
            char *tamanio_str = strtok(NULL, " ");
            token->tamanio = tamanio_str ? atoi(tamanio_str) : 0;
        }
        else if (strcmp(token->instruccion, "TAG") == 0){
            log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query_ejecutar->id, query_ejecutar->pc, token->instruccion);
            token->file_tag = strtok(NULL, " ");
            token->file_tag_destino = strtok(NULL, " ");
        }
        else if (strcmp(token->instruccion, "COMMIT") == 0 ||
                 strcmp(token->instruccion, "FLUSH") == 0 ||
                 strcmp(token->instruccion, "DELETE") == 0)
        {
            log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query_ejecutar->id, query_ejecutar->pc, token->instruccion);
            token->file_tag = strtok(NULL, " ");
        }
        else if (strcmp(token->instruccion, "END") == 0)
        {
            log_info(logger, "## Query %d: FETCH - Program Counter: %d - %s", query_ejecutar->id, query_ejecutar->pc, token->instruccion);
            // no tiene parámetros
        }
        log_info(logger, "Ejecutando instrucción: %s", token->instruccion);
        // dividir file:tag
        printf("file_tag: %s\n", token->file_tag);
        printf("file: %s\n", token->file);
        printf("tag: %s\n", token->tag);
        printf("direccion: %s\n", token->direccion);
        printf("contenido: %s\n", token->contenido);
        printf("tamanio: %u\n", token->tamanio);
        printf("file_tag_destino: %s\n", token->file_tag_destino);
        token->file = NULL;
        token->tag = NULL;
        if (token->file_tag){
            token->file = strtok(token->file_tag, ":");
            token->tag = strtok(NULL, ":");
        }
        ejecutar_instrucciones(token, conexion_storage, conexion_master, query_ejecutar, logger);
        free(token);
        query_ejecutar->pc++;
        log_info(logger, COLOR_AMARILLO "PC: %d" COLOR_RESET, query_ejecutar->pc);
        usleep(1000000);
    }

    fclose(archivo);
    uint32_t op = 10;
    send(conexion_master, &op, sizeof(uint32_t), 0);
    log_info(logger, COLOR_VERDE "Query %d finalizada correctamente" COLOR_RESET, query_ejecutar->id);
    send(conexion_master, &query_ejecutar->id, sizeof(uint8_t), 0);
    free(query_ejecutar->path_query);
    free(query_ejecutar);
}

t_tabla *buscar_tabla_de_paginas(uint16_t query_id){
    for (int i = 0; i < list_size(lista_de_tabla_de_paginas); i++){
        t_tabla *tabla_de_paginas = list_get(lista_de_tabla_de_paginas, i);
        if (tabla_de_paginas->query_id == query_id){
            return tabla_de_paginas;
        }
    }
    return NULL;
}

void ejecutar_instrucciones(probando *token, int conexion_storage, int conexion_master, PCB *pcb, t_log *logger){
    if (!token || !token->instruccion)
        return;
    if (strcmp(token->instruccion, "CREATE") == 0){
        t_tabla *tabla_de_paginas = malloc(sizeof(t_tabla));
        tabla_de_paginas->file = strdup(token->file);
        tabla_de_paginas->tag = strdup(token->tag);
        tabla_de_paginas->query_id = pcb->id;
        tabla_de_paginas->tabla_de_paginas = list_create();
        list_add(lista_de_tabla_de_paginas, tabla_de_paginas);
        printf("Tabla de paginas creada para query %d y file:%s tag:%s\n", pcb->id, token->file, token->tag);
        uint32_t op_create = 7;
        token->query_id = pcb->id;
        enviar_instruccion(conexion_storage, token, 7);
        printf("Instrucción enviada: %s\n", token->instruccion);
        t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
        if (worker_chequear_rta_y_abort(conexion_master, r, logger))
            return;
    }
    else if (strcmp(token->instruccion, "TRUNCATE") == 0){
        uint32_t op_create = 8;
        t_tabla *tabla_aux = buscar_tabla_de_paginas_por_file_tag(token->file, token->tag);
        llenar_tabla_de_paginas(tabla_aux->tabla_de_paginas, token->tamanio / TAM_BLOCK);
        token->query_id = pcb->id;
        enviar_instruccion(conexion_storage, token, 8);
        t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
        if (worker_chequear_rta_y_abort(conexion_master, r, logger))
            return;
    }
    else if (strcmp(token->instruccion, "WRITE") == 0){
        t_tabla *tabla_aux = buscar_tabla_de_paginas_por_file_tag(token->file, token->tag);
        log_info(logger, "La tabla tiene direcccion %p", tabla_aux);
        log_info(logger, "El file es : %s y el tag es: %s", token->file, token->tag);
        log_info(logger, "Tabla de paginas encontrada: %s %s", tabla_aux->file, tabla_aux->tag);
        int resultado =escribir_contenido_en_memoria(logger, conexion_storage, tabla_aux->tabla_de_paginas, atoi(token->direccion), token->contenido, token->file, token->tag);
        if(resultado == 1){
            token->query_id = pcb->id;
            worker_enviar_error_master(conexion_master, token->query_id, FS_ERR_FUERA_DE_LIMITE) ;
            //return;
        }

        int desplazamiento_fisica = atoi(token->direccion) % TAM_BLOCK;
        if(tabla_aux!=NULL){
        int nro_pag_fisica = obtener_nro_pagina(atoi(token->direccion), TAM_BLOCK);
        t_pagina* pagina_direccion = buscar_pagina(tabla_aux->tabla_de_paginas, nro_pag_fisica);
        int direccion_f = pagina_direccion->nro_marco*TAM_BLOCK+desplazamiento_fisica;
        log_info(logger, COLOR_VERDE "Query <%d>: Acción: <ESCRIBIR> - Dirección Física: <%d> - Valor: <%s>" COLOR_RESET, token->query_id, direccion_f , token->contenido);
        } else{
        log_info(logger, COLOR_VERDE "Query <%d>: Acción: <ESCRIBIR> - Dirección Física: <%d> - Valor: <%s>" COLOR_RESET, token->query_id,16 , token->contenido);
        }
    }
    else if (strcmp(token->instruccion, "READ") == 0){
        uint32_t op_create = 10;
        token->query_id = pcb->id;
        enviar_instruccion(conexion_storage, token, 10);
        t_tabla *tabla_aux = buscar_tabla_de_paginas_por_file_tag(token->file, token->tag);
        if(tabla_aux == NULL){
            t_tabla *tabla_de_paginas = malloc(sizeof(t_tabla));
            tabla_de_paginas->file = strdup(token->file);
            tabla_de_paginas->tag = strdup(token->tag);
            tabla_de_paginas->query_id = pcb->id;
            tabla_de_paginas->tabla_de_paginas = list_create();
            list_add(lista_de_tabla_de_paginas, tabla_de_paginas);
            printf("Tabla de paginas creada para query %d y file:%s tag:%s\n PORQUE NO EXISTIA", pcb->id, token->file, token->tag);
            tabla_aux = tabla_de_paginas;
        }
        char *contenido = leer_de_memoria(logger, conexion_storage, tabla_aux->tabla_de_paginas, atoi(token->direccion), token->tamanio, token->file, token->tag);
        if(contenido == NULL){
            token->query_id = pcb->id;
            worker_enviar_error_master(conexion_master, token->query_id, FS_ERR_FUERA_DE_LIMITE);
            return;
        }
        int desplazamiento_fisica = atoi(token->direccion) % TAM_BLOCK;
        
        if(tabla_aux!=NULL){
        int nro_pag_fisica = obtener_nro_pagina(atoi(token->direccion), TAM_BLOCK);
        t_pagina* pagina_direccion = buscar_pagina(tabla_aux->tabla_de_paginas, nro_pag_fisica);
        int direccion_f = pagina_direccion->nro_marco*TAM_BLOCK+desplazamiento_fisica;
        log_info(logger, COLOR_VERDE "Query <%d>: Acción: <LEER> - Dirección Física: <%d> - Valor: <%s>" COLOR_RESET, token->query_id, direccion_f ,contenido);
        } else{
        log_info(logger, COLOR_VERDE "Query <%d>: Acción: <LEER> - Dirección Física: <%d> - Valor: <%s>" COLOR_RESET, token->query_id,16 , contenido);
        }
        

        int cod_op = 100;
        t_paquete *paquete = crear_paquete(cod_op);

        agregar_a_paquete(paquete, &(pcb->id), sizeof(uint32_t));
        agregar_a_paquete(paquete, contenido, strlen(contenido) + 1);
        agregar_a_paquete(paquete, token->file, strlen(token->file) + 1);
        agregar_a_paquete(paquete, token->tag, strlen(token->tag) + 1);
        enviar_paquete(paquete, conexion_master);
        free(contenido);
        eliminar_paquete(paquete);
    }
    else if (strcmp(token->instruccion, "TAG") == 0){
        token->query_id = pcb->id;
        t_tabla *tabla_origen = buscar_tabla_de_paginas_por_file_tag(token->file, token->tag);
        if(tabla_origen == NULL){
            t_tabla *tabla_aux_origen = malloc(sizeof(t_tabla));
            tabla_aux_origen->file = strdup(token->file);
            tabla_aux_origen->tag = strdup(token->tag);
            tabla_aux_origen->query_id = pcb->id;
            tabla_aux_origen->tabla_de_paginas = list_create();
            list_add(lista_de_tabla_de_paginas, tabla_aux_origen);
            printf("Tabla de paginas creada para query %d y file:%s tag:%s\n PORQUE NO EXISTIA", pcb->id, token->file, token->tag);
            tabla_origen = tabla_aux_origen;
        }

        char *file_destino_aux = strdup(token->file_tag_destino);
        char *file_destino = strtok(file_destino_aux, ":");
        char *tag_destino = strtok(NULL, ":");
        t_tabla *tabla_destino = duplicar_tabla_de_paginas(tabla_origen);
        tabla_destino->file = strdup(file_destino);
        tabla_destino->tag = strdup(tag_destino);
        uint32_t op_create = 11;
        enviar_instruccion(conexion_storage, token, 11);
        t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
        if (worker_chequear_rta_y_abort(conexion_master, r, logger))
            return;
    }
    else if (strcmp(token->instruccion, "COMMIT") == 0){
        t_tabla *tabla_auxx = buscar_tabla_de_paginas_por_file_tag(token->file, token->tag);
        token->query_id = pcb->id;
        if (tabla_auxx == NULL){
            log_error(logger, "Tabla de paginas no encontrada");
            return;
        }
        for (int i = 0; i < list_size(tabla_auxx->tabla_de_paginas); i++){
            t_pagina *pagina = list_get(tabla_auxx->tabla_de_paginas, i);
            if (pagina == NULL){
                log_error(logger, "Pagina no encontrada");
                return;
            }
            log_info(logger, "Pagina %d", pagina->nro_pagina);
            // loguea el bit modificado de la pagina
            log_info(logger, "Bit modificado de la pagina %d: %d", pagina->nro_pagina, pagina->modificado);
            if (pagina->modificado == true){
                uint8_t operacion = 61;
                enviar_pagina_al_storage(conexion_storage, token->file, token->tag, pagina->nro_pagina, memoria->memoria_interna + pagina->nro_marco * TAM_BLOCK, TAM_BLOCK, operacion);
                t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
                log_info(logger, "Respuesta recibida de storage: %d", r.err);
                if (worker_chequear_rta_y_abort_flush(conexion_master, r, logger, token->query_id)) return;
                log_info(logger, COLOR_MAGENTA "Haciendo flush de la pagina %d" COLOR_RESET, pagina->nro_pagina);
                pagina->modificado = false;
            }
        }
        uint32_t op_create = 12;
        enviar_instruccion(conexion_storage, token, 12);
        t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
        if (worker_chequear_rta_y_abort(conexion_master, r, logger))
            return;
    } 
    else if (strcmp(token->instruccion, "FLUSH") == 0){
        token->query_id = pcb->id;
        t_tabla *tabla_auxx = buscar_tabla_de_paginas_por_file_tag(token->file, token->tag);
        if (tabla_auxx == NULL){
            log_error(logger, "Tabla de paginas no encontrada");
            return;
        }
        for (int i = 0; i < list_size(tabla_auxx->tabla_de_paginas); i++){
            t_pagina *pagina = list_get(tabla_auxx->tabla_de_paginas, i);
            if (pagina == NULL){
                log_error(logger, "Pagina no encontrada");
                return;
            }
            log_info(logger, "Pagina %d", pagina->nro_pagina);
            // loguea el bit modificado de la pagina
            log_info(logger, "Bit modificado de la pagina %d: %d", pagina->nro_pagina, pagina->modificado);
            if (pagina->modificado == true){
                uint8_t operacion = 91;
                enviar_pagina_al_storage(conexion_storage, token->file, token->tag, pagina->nro_pagina, memoria->memoria_interna + pagina->nro_marco * TAM_BLOCK, TAM_BLOCK, operacion);
                t_fs_resp res = worker_recibir_rta_storage(conexion_storage, logger);
                if (worker_chequear_rta_y_abort_flush(conexion_master, res, logger, token->query_id)) return;
                log_info(logger, COLOR_MAGENTA "Haciendo flush de la pagina %d" COLOR_RESET, pagina->nro_pagina);
                pagina->modificado = false;
                //busca en la tabla de marcos el marco donde esta la pagina que voy a hacer flush, haceme el for
                for(int i = 0; i < CANT_MARCOS; i++){
                    //logueame los bits de los marcos de la tabla de marcos
                    log_info(logger, "Bit modificado del marco %d: %d", i, tabla_de_marcos[i].modificado);
                    log_info(logger, "Bit uso del marco %d: %d", i, tabla_de_marcos[i].uso);
                    log_info(logger, "Nro pagina del marco %d: %d", i, tabla_de_marcos[i].nro_pagina);
                    if(tabla_de_marcos[i].nro_pagina == pagina->nro_pagina){
                        tabla_de_marcos[i].modificado = false;
                        break;
                    }
                }

            }
        }
        uint32_t op_create = 13;
        // enviar_instruccion(conexion_storage, token, 13);
    }
    else if (strcmp(token->instruccion, "DELETE") == 0){
        uint32_t op_create = 14;
        t_tabla *tabla_aux = buscar_tabla_de_paginas_por_file_tag(token->file, token->tag);
        
        // Primero: buscar y limpiar TODOS los marcos que tienen este file/tag
        for(int i = 0; i < CANT_MARCOS; i++){
            if(tabla_de_marcos[i].file != NULL && tabla_de_marcos[i].tag != NULL){
                if(strcmp(tabla_de_marcos[i].file, token->file) == 0 && 
                   strcmp(tabla_de_marcos[i].tag, token->tag) == 0){
                    // Limpiar el marco completamente
                    free(tabla_de_marcos[i].file);
                    free(tabla_de_marcos[i].tag);
                    tabla_de_marcos[i].file = NULL;
                    tabla_de_marcos[i].tag = NULL;
                    tabla_de_marcos[i].nro_pagina = -1;
                    tabla_de_marcos[i].modificado = false;
                    tabla_de_marcos[i].uso = false;
                    bitarray_clean_bit(memoria->bitarray_memoria, i);
                }
            }
        }
        
        // Segundo: eliminar TODAS las entradas de lista_lru que tengan este file/tag
        if(lista_lru != NULL){
            for(int i = list_size(lista_lru) - 1; i >= 0; i--){
                t_entrada_lru *entrada = list_get(lista_lru, i);
                if(entrada->file != NULL && entrada->tag != NULL){
                    if(strcmp(entrada->file, token->file) == 0 && 
                       strcmp(entrada->tag, token->tag) == 0){
                        t_entrada_lru *entrada_eliminada = list_remove(lista_lru, i);
                        free(entrada_eliminada->file);
                        free(entrada_eliminada->tag);
                        free(entrada_eliminada);
                    }
                }
            }
        }
        
        // Tercero: eliminar todas las páginas de la tabla de páginas (iterar de atrás hacia adelante)
        if(tabla_aux != NULL && tabla_aux->tabla_de_paginas != NULL){
            for(int i = list_size(tabla_aux->tabla_de_paginas) - 1; i >= 0; i--){
                t_pagina *pagina = list_remove(tabla_aux->tabla_de_paginas, i);
                free(pagina);
            }
        }
        
        // Cuarto: liberar y eliminar la tabla
        if(tabla_aux != NULL){
            free(tabla_aux->file);
            free(tabla_aux->tag);
            list_remove_element(lista_de_tabla_de_paginas, (void *)tabla_aux);
            if(tabla_aux->tabla_de_paginas != NULL){
                list_destroy(tabla_aux->tabla_de_paginas);
            }
            //free(tabla_aux);
        }
        
        enviar_instruccion(conexion_storage, token, 14);
        t_fs_resp r = worker_recibir_rta_storage(conexion_storage, logger);
        if (worker_chequear_rta_y_abort(conexion_master, r, logger))
            return;
    }
}

void *hilo_escucha_master(void *arg){
    hilos_args *args = (hilos_args *)arg;
    int conexion_master = args->conexion_master;
    t_log *logger = args->logger;

    while (1){
        uint32_t codigo;
        int recv_bytes = recv(conexion_master, &codigo, sizeof(uint32_t), MSG_WAITALL);
        if (recv_bytes <= 0){
            log_error(logger, "Desconectado del master o error en recv");
            break;
        }

        switch (codigo){
        case DESALOJO:
            log_warning(logger, "## Query <QUERY_ID>: Desalojada por pedido del Master");

            pthread_mutex_lock(&mutex_control);
            detener_ejecucion = true;
            pthread_mutex_unlock(&mutex_control);
            break;

        case DESALOJO_ERROR:
            log_warning(logger, "Recibí señal de DESALOJO del master");

            pthread_mutex_lock(&mutex_control);
            desalojo_error = true;
            detener_ejecucion = true;
            pthread_mutex_unlock(&mutex_control);
            break;    

        case QUERY_PATH2:{
            PCB *pcb = recibir_pcb(conexion_master);
            if (!pcb)
            {
                log_error(logger, "recibir_pcb devolvió NULL");
                break;
            }

            pthread_mutex_lock(&mutex_pending);
            list_add(cola_pendiente, pcb);
            pthread_mutex_unlock(&mutex_pending);
            sem_post(&sem_pending);
            log_info(logger, "## Query %d:  Query. El path de operaciones es: %s", pcb->id, pcb->path_query);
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

void *hilo_ejecutor(void *arg){
    hilos_args *args = (hilos_args *)arg;
    int conexion_master = args->conexion_master;
    int conexion_storage = args->conexion_storage;
    t_log *logger = args->logger;

    while (1){
        sem_wait(&sem_pending);

        pthread_mutex_lock(&mutex_pending);
        PCB *pcb = (PCB *)list_remove(cola_pendiente, 0);
        pthread_mutex_unlock(&mutex_pending);

        if (!pcb)
            continue;

        pthread_mutex_lock(&mutex_control);
        detener_ejecucion = false;
        pthread_mutex_unlock(&mutex_control);

        log_info(logger, COLOR_MAGENTA "Ejecutando query %d: %s" COLOR_RESET, pcb->id, pcb->path_query);
        leer_archivo_query(pcb, logger, conexion_master, conexion_storage);
    }
    return NULL;
}

void ciclo_worker(int conexion_master, int conexion_storage, t_log *logger){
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
    list_destroy_and_destroy_elements(cola_pendiente, (void (*)(void *))free);
    pthread_mutex_unlock(&mutex_pending);
}

void inicializar_configuracion(t_config *config_file){
    config = config_file;
    IP_MASTER = config_get_string_value(config, "IP_MASTER");
    PUERTO_MASTER = config_get_string_value(config, "PUERTO_MASTER");
    LOG_LEVEL = config_get_string_value(config, "LOG_LEVEL");
    IP_STORAGE = config_get_string_value(config, "IP_STORAGE");
    PUERTO_STORAGE = config_get_string_value(config, "PUERTO_STORAGE");
    TAM_MEMORIA = config_get_int_value(config, "TAM_MEMORIA");
    RETARDO_MEMORIA = config_get_int_value(config, "RETARDO_MEMORIA");
    ALGORITMO_REEMPLAZO = config_get_string_value(config, "ALGORITMO_REEMPLAZO");
    PATH_SCRIPTS = config_get_string_value(config, "PATH_SCRIPTS");
}

int main(int argc, char *argv[]){
    int *conexion_master = malloc(sizeof(int));
    int *conexion_storage = malloc(sizeof(int));

    char *archivo_config = argv[1];
    uint16_t id_worker = atoi(argv[2]);

    t_config *config_file = iniciar_config(archivo_config);
    inicializar_configuracion(config_file);
    int levelWorker = level_del_log(LOG_LEVEL);

    t_log *logger = iniciar_logger("worker.log", "WORKER_LOGGER", levelWorker);
    log_info(logger, "Hola! Soy un log");

    *conexion_master = crear_conexion(IP_MASTER, PUERTO_MASTER);
    *conexion_storage = crear_conexion(IP_STORAGE, PUERTO_STORAGE);

    fd_master=*conexion_master;
    fd_storage=*conexion_storage;

    int32_t handshake = WORKER;
    send(*conexion_master, &handshake, sizeof(int32_t), 0);

    int32_t result;
    recv(*conexion_master, &result, sizeof(int32_t), MSG_WAITALL);
    if (result == 0)
        log_info(logger, "Handshake OK");
    else
        log_error(logger, "Handshake ERROR");
    enviar_identificador(*conexion_master, id_worker);

    send(*conexion_storage, &handshake, sizeof(int32_t), 0);
    recv(*conexion_storage, &result, sizeof(int32_t), MSG_WAITALL);
    if (result == 0)
        log_info(logger, "Handshake OK");
    else
        log_error(logger, "Handshake ERROR");

    uint32_t BLOCK_SIZE = recibir_tamanio_bloque(*conexion_storage);
    TAM_BLOCK = BLOCK_SIZE;

    CANT_MARCOS = TAM_MEMORIA / BLOCK_SIZE;
    tabla_de_marcos = calloc(CANT_MARCOS, sizeof(t_marco));
    for (int i = 0; i < CANT_MARCOS; i++)
    {
        tabla_de_marcos[i].file = NULL;
        tabla_de_marcos[i].tag = NULL;
        tabla_de_marcos[i].uso = false;
        tabla_de_marcos[i].modificado = false;
    }
    printf("Tabla de marcos inicializada\n");
    for (int i = 0; i < CANT_MARCOS; i++)
    {
        printf("Marco %d: %s %s\n", i, tabla_de_marcos[i].file, tabla_de_marcos[i].tag);
    }

    memoria = inicializar_memoria(TAM_MEMORIA, BLOCK_SIZE, logger);

    int marco_libre = buscar_marco_libre(memoria->bitarray_memoria, logger);
    if (marco_libre == -1)
    {
        log_error(logger, "No hay marcos libres");
        return -1;
    }
    log_info(logger, "Marco libre: %d", marco_libre);

    enviar_identificador(*conexion_storage, id_worker);

    paquete(*conexion_master);
    paquete(*conexion_storage);

    lista_de_tabla_de_paginas = list_create();

    ciclo_worker(*conexion_master, *conexion_storage, logger);

    t_list *lista_conexiones = list_create();
    list_add(lista_conexiones, conexion_master);
    list_add(lista_conexiones, conexion_storage);

    terminar_programa(lista_conexiones, logger, config_file);

    return 0;
}
