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

void desconectar_modulo(int handshake, int cliente_fd, t_log* logger) {
    if(handshake == WORKER){
        // Eliminar fd de lista_workers si corresponde
        for (int i = 0; i < list_size(lista_workers); i++) {
            worker * worker_aux = (worker*)list_get(lista_workers, i);
            if (worker_aux->cpu_fd == cliente_fd) {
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

    // HACER HANDSHAKE ANTES DEL WHILE
    int handshake = hacer_handshake(*cliente_fd, logger);
    if (handshake == -1) {
        log_error(logger, "Handshake falló");
        close(*cliente_fd);
        free(cliente_fd);
        return NULL;
    }
    t_list* lista;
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
            
            uint32_t path_len = *(uint32_t*) list_get(lista, 0);
            char* path_original = list_get(lista, 1);
            char* path = strdup(path_original);
            uint8_t prioridad = *(uint8_t*) list_get(lista, 2);
            
            log_info(logger, "Registrado QUERY(fd=%d): path=%s prioridad=%d", *cliente_fd, path, prioridad);
            PCB *query = crear_pcb(*cliente_fd, path, path_len, prioridad);
            log_info(logger,"LA QUERY TIENE ID:%d",query->id);
            pthread_mutex_lock(&mutex_query);
            list_add(lista_querys, query); //agregamos el path de la query a la cola 
            queue_push(cola_ready,query); 
            //push(cola_ready_aging,query);   
            pthread_mutex_unlock(&mutex_query);
            query_aging(query);
            log_warning(logger,"Entra a la cola de READY");
            log_estado_workers( lista_workers, logger);
            worker *worker_prueba = seleccionar_worker(lista_workers, prioridad, ALGORITMO_PLANIFICACION);
            
            if(worker_prueba!=NULL){
                if(worker_prueba->libre==false){
                
                    log_info(logger, "Se desaloja la Query %d con prioridad %d del Worker %p", query->id, prioridad, worker_prueba);
                    //query = desalojar_worker(worker_prueba);
                    interrumpir(worker_prueba);//MANDO EL 9

                    
                    log_info(logger, "Worker %d desalojado correctamente", worker_prueba->id);
                    pthread_mutex_lock(&mutex_query);
                    queue_pop(cola_ready);
                    //pop(cola_ready_aging);
                    pthread_mutex_unlock(&mutex_query);
                    log_warning(logger,"SALE de la cola de READY");
                    worker_prueba->libre = false;
                    worker_prueba->prioridad = prioridad;
                    query->estado=EXEC;
                    log_info(logger,"El Worker seleccionado es el WORKER :%d con fd:%d",worker_prueba->id,worker_prueba->cpu_fd);
                    
                    uint32_t cancelar_query = 1;
                    enviar_pcb(worker_prueba->cpu_fd, query, cancelar_query);
                    log_warning(logger,"Se envio el ID de la QUERY al worker");
                    printf("EL PATH SE MANDO\n");
                    log_info(logger, "Se envía la Query <%d> al Worker <%d>", query->id, worker_prueba->id);
                }
                else{
                    pthread_mutex_lock(&mutex_query);
                    queue_pop(cola_ready);
                    //pop(cola_ready_aging);
                    pthread_mutex_unlock(&mutex_query);
                    log_warning(logger,"SALE de la cola de READY");
                    worker_prueba->libre = false;
                    worker_prueba->prioridad = prioridad;
                    query->estado=EXEC;
                    log_info(logger,"El Worker seleccionado es el WORKER :%d con fd:%d",worker_prueba->id,worker_prueba->cpu_fd);
                    enviar_pcb(worker_prueba->cpu_fd, query, query_path);
                    log_warning(logger,"Se envio el ID de la QUERY al worker");
                    printf("EL PATH SE MANDO\n");
                    log_info(logger, "Se envía la Query <%d> al Worker <%d>", query->id, worker_prueba->id);
                }
                
            }
            else{log_error(logger, "No hay WORKER DISPONIBLE, no se puede reenviar el path");
            log_warning(logger, "El worker NO DISPONIBLE es %p", worker_prueba);
            } 
            //free(worker_prueba);
            list_destroy_and_destroy_elements(lista, free);
            free(path);
            break;

        case WORKER:
            lista = recibir_paquete(*cliente_fd);
            uint16_t identificador = *(uint16_t*) list_get(lista, 0);
            worker* worker_nuevo = crear_worker(identificador,*cliente_fd);
            pthread_mutex_lock(&mutex_worker);
            list_add(lista_workers, worker_nuevo);
            pthread_mutex_unlock(&mutex_worker);
            log_info(logger,"Se conecta el Worker %d - Cantidad total de Workers: %d",worker_nuevo->id, list_size(lista_workers));
            break;

        case QUERY_FINISH:
                log_warning(logger,"SE FINALIZO LA QUERY");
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
                /*if (!queue_is_empty(cola_ready)) {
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

                    log_info(logger, "Se envia la Query <%d> al Worker <%d>",
                            query_next->id, worker_terminado->id);
                }*/
                if (list_size(cola_ready_aging)>0) {
                    pthread_mutex_lock(&mutex_query);
                    //PCB* query_next = (PCB*) queue_pop(cola_ready_aging);
                    PCB* query_next = (PCB*) pop(cola_ready_aging);
                    pthread_mutex_unlock(&mutex_query);
                    log_info(logger, "Asignando Query %d desde READY al Worker %d", query_next->id, worker_terminado->id);    

                    query_next->estado = EXEC;
                    worker_terminado->libre = false;

                    uint32_t path_len = query_next->path_length;
                    printf("EL PATH LENGTH ES: %d\n", path_len);
                    printf("EL PATH ES: %s\n", query_next->path_query);
                    enviar_pcb(worker_terminado->cpu_fd, query_next, query_path);

                    log_info(logger, COLOR_MAGENTA "Se envia la Query <%d> al Worker <%d>" COLOR_RESET, query_next->id, worker_terminado->id);
                }
                else {
                    log_info(logger, "No hay queries en READY para asignar al Worker %d",
                            worker_terminado->id);
                }
                sem_post(&sem_replanificar);
                break;
        case QUERY_DESALOJADA:
                PCB* query_desalojada = recibir_pcb(*cliente_fd);
                log_info(logger, COLOR_CIAN "Query %d desalojada con PC=%d y estado %d" COLOR_RESET, query_desalojada->id, query_desalojada->pc,query_desalojada->estado);
                query_desalojada->estado = READY; 
                pthread_mutex_lock(&mutex_query);
                list_add(cola_ready_aging, query_desalojada);
                pthread_mutex_unlock(&mutex_query);
                sem_post(&sem_aging);
                //sem_post(&sem_replanificar);
                log_info(logger, "Query %d desalojada y agregada a la cola de READY", query_desalojada->id);

                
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