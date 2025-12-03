#include "comunicaciones.h"
#include "planificador.h"
#include "pcb_io.h"
#include <semaphore.h>

#define COLOR_RESET   "\033[0m"
#define COLOR_ROJO    "\033[1;31m"
#define COLOR_VERDE   "\033[1;32m"
#define COLOR_AMARILLO "\033[1;33m"
#define COLOR_AZUL    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CIAN    "\033[1;36m"
t_list* lista_workers;
t_list* lista_querys;
t_queue *cola_ready;
t_list *cola_ready_aging;

pthread_mutex_t mutex_query = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_worker = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_query_id = PTHREAD_MUTEX_INITIALIZER;

sem_t sem_replanificar; 
sem_t sem_aging;

extern char* ALGORITMO_PLANIFICACION;	
PCB* buscar_query_por_id(uint8_t query_id, t_log* logger);

void inicializar_semaforos(void){
    sem_init(&sem_replanificar, 0, 0);
    sem_init(&sem_aging, 0, 1);
}

void inicializar_listas(void){
    lista_workers = list_create();
    lista_querys = list_create();
    cola_ready = queue_create();
    cola_ready_aging = list_create();
}

int hacer_handshake(int socket_cliente, t_log* logger) {
    int32_t handshake;
    int32_t resultOk = 0, resultError = -1;
    size_t bytes;

    bytes = recv(socket_cliente, &handshake, sizeof(int32_t), MSG_WAITALL);
    if (bytes != sizeof(int32_t)) {
        log_error(logger, "Handshake inválido");
        send(socket_cliente, &resultError, sizeof(int32_t), 0);
        close(socket_cliente);
        return -1;
    }
    send(socket_cliente, &resultOk, sizeof(int32_t), 0);

    return handshake;
}
void enviar_error_a_query_control(uint8_t query_id, uint8_t error_code, t_log* logger) {
    PCB* q = buscar_query_por_id(query_id, logger);
    if (!q) {
        log_error(logger, "No se encontro Query %d para reenviar error %d", query_id, error_code);
        return;
    }

    
    uint32_t cod_op_error = 100;
    send(q->fd_query, &cod_op_error, sizeof(uint32_t), 0);
    send(q->fd_query, &error_code, sizeof(uint8_t), 0);

    
    q->estado = EXIT;
}
void error_query(uint8_t query_id, t_log* logger) {
    for (int i = 0; i < list_size(lista_querys); i++) {
        PCB* query_aux = (PCB*)list_get(lista_querys, i);
        if (query_aux->id == query_id) {
            uint32_t cod_op_finish = 100;
            send(query_aux->fd_query, &cod_op_finish, sizeof(uint32_t), 0);
            break;
        }
    }
}

worker* buscar_worker_por_query_id(uint8_t query_id, t_log* logger) {
    for (int i = 0; i < list_size(lista_workers); i++) {
        worker* worker_aux = (worker*)list_get(lista_workers, i);
        if (worker_aux->query_id == query_id) {
            return worker_aux;
        }
    }
    return NULL;
}

PCB* buscar_query_por_id(uint8_t query_id, t_log* logger) {
    if(list_is_empty(lista_querys)){
        return NULL;
    }
    for (int i = 0; i < list_size(lista_querys); i++) {
        PCB* query_aux = (PCB*)list_get(lista_querys, i);
        if (query_aux->id == query_id) {
            return query_aux;
        }
    }
    return NULL;
}
void desconectar_modulo(int handshake, int cliente_fd, t_log* logger) {
    if(handshake == WORKER){
        // Eliminar fd de lista_workers si corresponde
        for (int i = 0; i < list_size(lista_workers); i++) {
            worker * worker_aux = (worker*)list_get(lista_workers, i);
            if (worker_aux->cpu_fd == cliente_fd) {
                error_query(worker_aux->query_id, logger);
                log_info(logger, "Se terminó la Query <%d> en el Worker <%d>", worker_aux->query_id, worker_aux->id);
                worker* eliminado = list_remove(lista_workers, i);
                log_info(logger,"Se desconecta el Worker <%d> - Se finaliza la Query <QUERY_ID> - Cantidad total de Workers: %d",worker_aux->id,list_size(lista_workers)); 
                free(eliminado);
                break;
            }
        } 
    } else if(handshake == QUERY){
        for (int i = 0; i < list_size(lista_querys); i++) {
            PCB * query_aux = (PCB*)list_get(lista_querys, i);



            if (query_aux->fd_query == cliente_fd) {
                if(query_aux->estado == EXEC){
                    worker* worker_aux = buscar_worker_por_query_id(query_aux->id, logger);
                    if(worker_aux == NULL){
                        log_error(logger, "El worker se desconecto antes de que la query terminara");
                        break;
                    }
                    interrumpir(worker_aux);
                    worker_aux->libre = true;
                    worker_aux->query_id = 0;
                    
                }
                list_remove(lista_querys, i); // sacar de lista_querys
                log_info(logger,"Se desconecta un Query Control. Se finaliza la Query %d ...",query_aux->id);
                // NO hacer free(query_aux) todavia, si puede estar en cola_ready
                // por ahora se desconecta la query pero puede estar pendiente en READY 
                break;
            }
        }  
    }
    close(cliente_fd);
}

void* atender_cliente(void* args_ptr) {
    argumentos_hilo* args = (argumentos_hilo*) args_ptr;
    int *cliente_fd = malloc(sizeof(int));
    *cliente_fd = args->cliente_fd;
    uint32_t query_path = 1;
    t_log* logger = args->unLogger;
    free(args);

    int handshake = hacer_handshake(*cliente_fd, logger);
    if (handshake == -1) {
        log_error(logger, "Handshake falló");
        close(*cliente_fd);
        free(cliente_fd);
        return NULL;
    }
    
    t_list* lista = NULL;
    while (1) {

       
        int cod_op = recibir_operacion(*cliente_fd);
        log_info(logger, "El cod_op es: %d", cod_op);
        switch (cod_op) {
        case MENSAJE:
            recibir_mensaje(*cliente_fd, logger);
            break;
            
        case PAQUETE:
            lista = recibir_paquete(*cliente_fd);
            log_info(logger, "Me llegaron los siguientes valores:\n");
            list_iterate(lista, (void*) iterator);
            list_destroy_and_destroy_elements(lista, free);
            break;

        case QUERY:
            
            // Recibir paquete con path y prioridad
            lista = recibir_paquete(*cliente_fd);
            if(lista == NULL){
                log_error(logger, "Error al recibir query");
                break;
            }
            
            uint32_t path_len = *(uint32_t*) list_get(lista, 0);
            char* path_original = list_get(lista, 1);
            char* path = strdup(path_original);
            uint8_t prioridad = *(uint8_t*) list_get(lista, 2);
            
            log_info(logger, "Registrado QUERY(fd=%d): path=%s prioridad=%d", *cliente_fd, path, prioridad);
            PCB *query = crear_pcb(*cliente_fd, path, path_len, prioridad);
            log_info(logger,"LA QUERY TIENE ID:%d",query->id);
            pthread_mutex_lock(&mutex_query);
            list_add(lista_querys, query); //agregamos el path de la query a la cola 
            //queue_push(cola_ready,query); 
            push(cola_ready_aging,query);   
            pthread_mutex_unlock(&mutex_query);
            if(strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0){
                sem_post(&sem_replanificar);
                query_aging(query);// le hace el post al planificador
            } else {
                sem_post(&sem_replanificar);
            }
            log_warning(logger,"Entra a la cola de READY");
            log_estado_workers( lista_workers, logger);
            
            //free(worker_prueba);
            list_destroy_and_destroy_elements(lista, free);
            free(path);
            log_info(logger, "Se rompe aca 3");
            break;

        case WORKER:
            lista = recibir_paquete(*cliente_fd);
            if(lista == NULL){
                log_error(logger, "Error al recibir worker");
                break;
            }
            uint16_t identificador = *(uint16_t*) list_get(lista, 0);
            worker* worker_nuevo = crear_worker(identificador,*cliente_fd);
            pthread_mutex_lock(&mutex_worker);
            list_add(lista_workers, worker_nuevo);
            pthread_mutex_unlock(&mutex_worker);
            log_info(logger,"Se conecta el Worker %d - Cantidad total de Workers: %d",worker_nuevo->id, list_size(lista_workers));
            sem_post(&sem_replanificar); //sacar?
            break;

        case QUERY_FINISH:
                log_warning(logger,"SE FINALIZO LA QUERY");
                uint8_t query_id_finalizada = 0;
                recv(*cliente_fd, &query_id_finalizada, sizeof(uint8_t), 0);
                log_info(logger, "Query %d finalizada", query_id_finalizada);
                for (int i = 0; i < list_size(lista_querys); i++) {
                    PCB* query_aux = (PCB*) list_get(lista_querys, i);
                    if (query_aux->id == query_id_finalizada) {
                        query_aux->estado = EXIT;
                        log_info(logger, "Query %d finalizada", query_aux->id);
                        uint32_t cod_op_finish = 25;
                        send(query_aux->fd_query, &cod_op_finish, sizeof(uint32_t), 0);
                       // list_remove(lista_querys, i);
                        break;
                    }
                }
                //buscar worker que finalizo la query
                worker* worker_terminado = NULL;
                for (int i = 0; i < list_size(lista_workers); i++) {
                    worker* worker_aux = (worker*) list_get(lista_workers, i);
                    if (worker_aux->cpu_fd == *cliente_fd) { // usamos el fd del cliente que envió QUERY_FINISH
                        worker_terminado = worker_aux;
                        break;
                    }
                }
                if (worker_terminado == NULL) {
                    log_error(logger, "No se encontró el worker que termino la query (fd=%d)", *cliente_fd);
                    break;
                }
                // marcar worker como libre
                worker_terminado->libre = true;
                log_info(logger, "Se libera el Worker %d", worker_terminado->id);

                // sacar query de cola de ready
                if (!queue_is_empty(cola_ready)) {
                    pthread_mutex_lock(&mutex_query);
                    PCB* query_next = (PCB*) queue_pop(cola_ready);
                    //PCB* query_next_aging = (PCB*) pop(cola_ready_aging);
                    pthread_mutex_unlock(&mutex_query);
                    log_info(logger, "Asignando Query %d desde READY al Worker %d",
                            query_next->id, worker_terminado->id);    

                    query_next->estado = EXEC;
                    worker_terminado->libre = false;

                    uint32_t path_len = query_next->path_length;
                    printf("EL PATH LENGTH ES: %d\n", path_len);
                    printf("EL PATH ES: %s\n", query_next->path_query);
                    enviar_pcb(worker_terminado->cpu_fd, query_next, query_path);

                    log_info(logger, "Se envia la Query <%d> al Worker <%d>", query_next->id, worker_terminado->id);
                } else {
                    log_info(logger, "No hay queries en READY para asignar al Worker %d", worker_terminado->id);
                }
                sem_post(&sem_replanificar);
                
                break;
        case QUERY_DESALOJADA:
                PCB* query_desalojada = recibir_pcb(*cliente_fd);
                if(query_desalojada == NULL){
                    log_error(logger, "Error al recibir query desalojada");
                    break;
                }
                query_desalojada->estado = READY;
                //si fue removida de la lista de querys, no hacer nada, loguear que la query fue removida de la lista de querys
                if(buscar_query_por_id(query_desalojada->id, logger) == NULL){
                    log_info(logger, "Query %d fue removida de la lista de querys", query_desalojada->id);
                    sem_post(&sem_replanificar);
                    break;
                }
                // quiero buscar en la lista de querys y cambiar el estado de la query desalojada a READY
                // logeame l
                log_info(logger, COLOR_AMARILLO "Lista de querys:" COLOR_RESET);
                //logueame el tamaño de la lista de querys
                log_info(logger, COLOR_AMARILLO "Tamaño de la lista de querys: %d" COLOR_RESET, list_size(lista_querys));
                for (int i = 0; i < list_size(lista_querys); i++) {
                    PCB* query_aux = (PCB*) list_get(lista_querys, i);
                    if (query_aux->id == query_desalojada->id) {
                        query_aux->estado = READY;
                        query_aux->pc = query_desalojada->pc;
                        query_aux->prioridad = query_desalojada->prioridad;
                        pthread_mutex_lock(&mutex_query);
                        push(cola_ready_aging, query_aux);
                        pthread_mutex_unlock(&mutex_query);
                        log_info(logger, COLOR_VERDE "Query %d desalojada con estado %d" COLOR_RESET, query_aux->id, query_aux->estado);
                        break;
                    }
                }
                //log_info(logger, COLOR_ROJO "Query %d desalojada con estado %d" COLOR_RESET, query_desalojada->id, query_desalojada->estado);
               // log_info(logger, COLOR_AZUL "Query %d desalojada con PC=%d" COLOR_RESET, query_desalojada->id, query_desalojada->pc);
                //pthread_mutex_lock(&mutex_query);
                //push(cola_ready_aging, query_desalojada);
                //pthread_mutex_unlock(&mutex_query);
                //sem_post(&sem_aging);
                sem_post(&sem_replanificar);
                send(query_desalojada->fd_query, &query_desalojada->id, sizeof(uint8_t), 0);
                log_info(logger, "Query %d desalojada y agregada a la cola de READY", query_desalojada->id);

                
                break;
        case QUERY_READ:
            lista = recibir_paquete(*cliente_fd);
            if(lista == NULL){
                log_error(logger, "Error al recibir query read");
                break;
            }
            uint8_t query_id = *(uint8_t*) list_get(lista, 0);
            char* contenido = list_get(lista, 1);
            char* file = list_get(lista, 2);
            char* tag = list_get(lista, 3);
            log_info(logger, "Contenido leido: %s", contenido);
            //haceme una funcion para reenviar el contenido ala query segun su id
            for (int i = 0; i < list_size(lista_querys); i++) {
                PCB* query_aux = (PCB*) list_get(lista_querys, i);
                if (query_aux->id == query_id) {
                    op_code cod_op = 0;
                    t_paquete* paquete = crear_paquete(cod_op);
                    agregar_a_paquete(paquete, contenido, strlen(contenido)+1);
                    agregar_a_paquete(paquete, file, strlen(file)+1);
                    agregar_a_paquete(paquete, tag, strlen(tag)+1);
                    enviar_paquete(paquete, query_aux->fd_query);
                    eliminar_paquete(paquete);
                    free(contenido);
                    free(file);
                    free(tag);
                    break;
                }
            }
            
                break;
        case WORKER_FS_ERROR:
            lista = recibir_paquete(*cliente_fd);
            if (!lista) {
                log_error(logger, "WORKER_FS_ERROR: paquete NULL");
                break;
            }

            uint8_t query_id2 = *(uint8_t*) list_get(lista, 0);
            uint8_t error_code = *(uint8_t*) list_get(lista, 1);

            log_error(logger, "WORKER_FS_ERROR -> Query=%d ErrorCode=%d", query_id2, error_code);

            enviar_error_a_query_control(query_id2, error_code, logger);
            worker* w = buscar_worker_por_query_id(query_id2, logger);
            if (w) {
                interrumpir(w);
                w->libre = true;
                w->query_id = 0;
                log_info(logger, "Worker %d liberado por error de FS en Query %d", w->id, query_id2);
            }

            sem_post(&sem_replanificar);

            list_destroy_and_destroy_elements(lista, free);
            break;
        case -1:
            desconectar_modulo(handshake, *cliente_fd, logger);
            free(cliente_fd);
            return NULL;
            
        default:
            log_warning(logger, "Operación desconocida: %d", cod_op);
            break;
        }
    }
    return NULL;
}

int esperar_cliente(int socket_servidor, t_log* logger) {
    inicializar_listas();
    inicializar_semaforos();
    pthread_t thread_replanificador;
    pthread_create(&thread_replanificador, NULL, hilo_replanificador, (void*) logger);
    pthread_detach(thread_replanificador);
    while (1) {
        int cliente_fd = accept(socket_servidor, NULL, NULL);
        log_info(logger, "Se conectó un cliente!");

        argumentos_hilo* args = malloc(sizeof(argumentos_hilo));
        args->cliente_fd = cliente_fd;
        args->unLogger = logger;

        pthread_t thread;
        pthread_create(&thread, NULL, atender_cliente, (void*) args);
        pthread_detach(thread);
    }
}