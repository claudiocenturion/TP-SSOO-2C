#include "comunicaciones.h"
#include "planificador.h"
#include "pcb_io.h"
#include <semaphore.h>

#define COLOR_RESET "\033[0m"
#define COLOR_ROJO "\033[1;31m"
#define COLOR_VERDE "\033[1;32m"
#define COLOR_AMARILLO "\033[1;33m"
#define COLOR_AZUL "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CIAN "\033[1;36m"
t_list *lista_workers;
t_list *lista_querys;
t_queue *cola_ready;
t_list *cola_ready_aging;

pthread_mutex_t mutex_query = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_worker = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_query_id = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t mutex_cola_ready = PTHREAD_MUTEX_INITIALIZER;

sem_t sem_replanificar;
sem_t sem_iniciar_planificador;

extern char *ALGORITMO_PLANIFICACION;
extern char *TIEMPO_AGING;
PCB *buscar_query_por_id(uint8_t query_id, t_log *logger);

void inicializar_semaforos(void){
    sem_init(&sem_replanificar, 0, 0);
    sem_init(&sem_iniciar_planificador, 0, 0);
}

void inicializar_listas(void){
    lista_workers = list_create();
    lista_querys = list_create();
    cola_ready = queue_create();
    cola_ready_aging = list_create();
}

int hacer_handshake(int socket_cliente, t_log *logger){
    int32_t handshake;
    int32_t resultOk = 0, resultError = -1;
    size_t bytes;

    bytes = recv(socket_cliente, &handshake, sizeof(int32_t), MSG_WAITALL);
    if (bytes != sizeof(int32_t)){
        log_error(logger, "Handshake inválido");
        send(socket_cliente, &resultError, sizeof(int32_t), 0);
        close(socket_cliente);
        return -1;
    }
    send(socket_cliente, &resultOk, sizeof(int32_t), 0);
    return handshake;
}
void enviar_error_a_query_control(uint8_t query_id, uint8_t error_code, t_log *logger){
    PCB *q = buscar_query_por_id(query_id, logger);
    if (!q){
        log_error(logger, "No se encontro Query %d para reenviar error %d", query_id, error_code);
        return;
    }

    uint32_t cod_op_error = 100;
    send(q->fd_query, &cod_op_error, sizeof(uint32_t), 0);
    send(q->fd_query, &error_code, sizeof(uint8_t), 0);

    q->estado = EXIT;
}

worker *buscar_worker_por_query_id(uint8_t query_id, t_log *logger){
    for (int i = 0; i < list_size(lista_workers); i++){
        pthread_mutex_lock(&mutex_worker);
        worker *worker_aux = (worker *)list_get(lista_workers, i);
        pthread_mutex_unlock(&mutex_worker);
        if (worker_aux->query_id == query_id){
            return worker_aux;
        }
    }
    return NULL;
}

PCB *buscar_query_por_id(uint8_t query_id, t_log *logger){
    if (list_is_empty(lista_querys)){
        return NULL;
    }
    for (int i = 0; i < list_size(lista_querys); i++){
        pthread_mutex_lock(&mutex_query);
        PCB *query_aux = (PCB *)list_get(lista_querys, i);
        pthread_mutex_unlock(&mutex_query);
        if (query_aux->id == query_id){
            return query_aux;
        }
    }
    return NULL;
}
void eliminar_query_de_cola_ready(uint8_t query_id){
    for (int i = 0; i < list_size(cola_ready_aging); i++){
        pthread_mutex_lock(&mutex_cola_ready);
        PCB *query_aux = (PCB *)list_get(cola_ready_aging, i);
        pthread_mutex_unlock(&mutex_cola_ready);
        if (query_aux->id == query_id){
            list_remove(cola_ready_aging, i);
        }
    }
}

worker* buscar_worker_por_fd(int cliente_fd){
    for (int i = 0; i < list_size(lista_workers); i++){
        pthread_mutex_lock(&mutex_worker);
        worker *worker_aux = (worker *)list_get(lista_workers, i);
        pthread_mutex_unlock(&mutex_worker);
        if (worker_aux->cpu_fd == cliente_fd){
            return worker_aux;
        }
    }
    return NULL;
}

PCB* buscar_query_por_fd(int cliente_fd){
    for (int i = 0; i < list_size(lista_querys); i++){
        pthread_mutex_lock(&mutex_query);
        PCB *query_aux = (PCB *)list_get(lista_querys, i);
        pthread_mutex_unlock(&mutex_query);
        if (query_aux->fd_query == cliente_fd){
            return query_aux;
        }
    }
    return NULL;
}

void desconectar_modulo(int handshake, int cliente_fd, t_log *logger){
    if (handshake == WORKER){
        // Eliminar fd de lista_workers si corresponde
        worker* worker_desconectado = buscar_worker_por_fd(cliente_fd);
        enviar_error_a_query_control(worker_desconectado->query_id, WORKER_DESCONECTADO, logger);
        log_info(logger, "Se terminó la Query <%d> en el Worker <%d>", worker_desconectado->query_id, worker_desconectado->id);
        pthread_mutex_lock(&mutex_worker);
        list_remove_element(lista_workers, worker_desconectado);
        pthread_mutex_unlock(&mutex_worker);
        log_info(logger, "Se desconecta el Worker <%d> - Se finaliza la Query <%d> - Cantidad total de Workers: %d", worker_desconectado->id, worker_desconectado->query_id, list_size(lista_workers));
        free(worker_desconectado);
    }
    else if (handshake == QUERY){
        PCB* query_desconectada = buscar_query_por_fd(cliente_fd);
        if (query_desconectada->estado == EXEC){
            worker *worker_ejecutando = buscar_worker_por_query_id(query_desconectada->id, logger);
            if (worker_ejecutando == NULL){
                log_error(logger, "El worker se desconecto antes de que la query terminara");
                return;
            }
            interrumpir(worker_ejecutando);
            worker_ejecutando->libre = true;
            worker_ejecutando->query_id = 0;
            worker_ejecutando->prioridad = UINT8_MAX;
            query_desconectada->estado = EXIT;
            eliminar_query_de_cola_ready(query_desconectada->id);
            sem_post(&sem_replanificar);
        }
        else if(query_desconectada->estado == READY){
                query_desconectada->estado = EXIT;
                eliminar_query_de_cola_ready(query_desconectada->id);
                sem_post(&sem_replanificar);
                return;
        }
        log_info(logger, "Se desconecta un Query Control. Se finaliza la Query <%d> con prioridad <%d>. Nivel multiprocesamiento <%d>.", query_desconectada->id, query_desconectada->prioridad, list_size(lista_querys)-1);
        pthread_mutex_lock(&mutex_query);
        list_remove_element(lista_querys, query_desconectada);
        pthread_mutex_unlock(&mutex_query);
                //hacer free del PCB
        
        return;
    }
    close(cliente_fd);
}



void *atender_cliente(void *args_ptr){
    argumentos_hilo *args = (argumentos_hilo *)args_ptr;
    int *cliente_fd = malloc(sizeof(int));
    *cliente_fd = args->cliente_fd;
    uint32_t query_path = 1;
    t_log *logger = args->unLogger;
    free(args);

    int handshake = hacer_handshake(*cliente_fd, logger);
    if (handshake == -1){
        log_error(logger, "Handshake falló");
        close(*cliente_fd);
        free(cliente_fd);
        return NULL;
    }

    t_list *lista = NULL;
    while (1){
        int cod_op = recibir_operacion(*cliente_fd);
        //log_info(logger, "El cod_op es: %d", cod_op);
        switch (cod_op){
        case MENSAJE:
            recibir_mensaje(*cliente_fd, logger);
            break;

        case PAQUETE:
            lista = recibir_paquete(*cliente_fd);
            log_info(logger, "Me llegaron los siguientes valores:\n");
            list_iterate(lista, (void *)iterator);
            list_destroy_and_destroy_elements(lista, free);
            break;

        case QUERY:
            lista = recibir_paquete(*cliente_fd);
            if (lista == NULL){
                log_error(logger, "Error al recibir query");
                break;
            }
            uint32_t path_len = *(uint32_t *)list_get(lista, 0);
            char *path_original = list_get(lista, 1);
            char *path = strdup(path_original);
            uint8_t prioridad = *(uint8_t *)list_get(lista, 2);
            PCB *query = crear_pcb(*cliente_fd, path, path_len, prioridad);
            log_info(logger, "Se conecta un Query Control para ejecutar la Query <%s> con prioridad <%d> - Id asignado: <%d>. Nivel multiprocesamiento <%d>", path, prioridad, query->id, list_size(lista_querys));
            pthread_mutex_lock(&mutex_query);
            list_add(lista_querys, query); 
            pthread_mutex_unlock(&mutex_query);
            pthread_mutex_lock(&mutex_cola_ready);
            push(cola_ready_aging, query);
            pthread_mutex_unlock(&mutex_cola_ready);
            if (strcmp(ALGORITMO_PLANIFICACION, "PRIORIDADES") == 0 && atoi(TIEMPO_AGING) != 0){
                sem_post(&sem_replanificar);
                query_aging(query->id, logger);
            }else{
                sem_post(&sem_replanificar);
            }
            list_destroy_and_destroy_elements(lista, free);
            free(path);
            break;

        case WORKER:
            lista = recibir_paquete(*cliente_fd);
            if (lista == NULL)
            {
                log_error(logger, "Error al recibir worker");
                break;
            }
            uint16_t identificador = *(uint16_t *)list_get(lista, 0);
            worker *worker_nuevo = crear_worker(identificador, *cliente_fd);
            pthread_mutex_lock(&mutex_worker);
            list_add(lista_workers, worker_nuevo);
            pthread_mutex_unlock(&mutex_worker);
            log_info(logger, "Se conecta el Worker %d - Cantidad total de Workers: %d", worker_nuevo->id, list_size(lista_workers));
            if(list_size(lista_querys) > 0){
                sem_post(&sem_replanificar);
            }
            list_destroy_and_destroy_elements(lista, free);
            break;

        case QUERY_FINISH:
            uint8_t query_id_finalizada = 0;
            recv(*cliente_fd, &query_id_finalizada, sizeof(uint8_t), MSG_WAITALL);

            PCB* query_terminada = buscar_query_por_id(query_id_finalizada, logger);
            if (query_terminada == NULL){
                //log_info(logger, "Query %d fue removida de la lista de querys", query_desalojada->id);
                sem_post(&sem_replanificar);
                break;
            }

            pthread_mutex_lock(&query_terminada->mutex);
            query_terminada->estado = EXIT;
            pthread_mutex_unlock(&query_terminada->mutex);
            int cod_op_finish = 25;
            send(query_terminada->fd_query, &cod_op_finish, sizeof(uint32_t), 0);

            worker *worker_terminado = buscar_worker_por_fd(*cliente_fd);
            if (worker_terminado == NULL){
                log_error(logger, "No se encontró el worker que termino la query (fd=%d)", *cliente_fd);
                break;
            }
            pthread_mutex_lock(&worker_terminado->mutex);
            worker_terminado->libre = true;
            worker_terminado->query_id = 0;
            worker_terminado->prioridad = UINT8_MAX; 
            pthread_mutex_unlock(&worker_terminado->mutex);
            log_info(logger, "## Se terminó la Query <%d> en el Worker <%d>", query_id_finalizada, worker_terminado->id);
            //destruir_pcb(query_terminada);
            
            sem_post(&sem_replanificar);

            break;
        case QUERY_DESALOJADA:
            PCB *query_desalojada = recibir_pcb(*cliente_fd);
            if (query_desalojada == NULL){
                log_error(logger, "Error al recibir query desalojada");
                break;
            }
            if (buscar_query_por_id(query_desalojada->id, logger) == NULL){
                log_info(logger, "Query %d fue removida de la lista de querys", query_desalojada->id);
                sem_post(&sem_replanificar);
                break;
            }

            PCB* query_original = buscar_query_por_id(query_desalojada->id, logger);
            if (query_original == NULL){
                log_error(logger, "No se encontró la query %d", query_desalojada->id);
                break;
            }
            pthread_mutex_lock(&query_original->mutex);
            query_original->estado = READY;
            query_original->pc = query_desalojada->pc;
            query_original->prioridad = query_desalojada->prioridad;
            pthread_mutex_unlock(&query_original->mutex);
            sem_post(&query_original->sem_aging_query);

            pthread_mutex_lock(&mutex_cola_ready);
            push(cola_ready_aging, query_original);
            pthread_mutex_unlock(&mutex_cola_ready);
            destruir_pcb(query_desalojada);
            break;
            
        case QUERY_READ:
            lista = recibir_paquete(*cliente_fd);
            if (lista == NULL){
                log_error(logger, "Error al recibir query read");
                break;
            }
            uint8_t query_id = *(uint8_t *)list_get(lista, 0);
            char *contenido = list_get(lista, 1);
            char *file = list_get(lista, 2);
            char *tag = list_get(lista, 3);
            //log_info(logger, "Contenido leido: %s", contenido);
            worker *worker_read = buscar_worker_por_fd(*cliente_fd);

            PCB* query_read = buscar_query_por_id(query_id, logger);
                op_code cod_op = 0;
                t_paquete *paquete = crear_paquete(cod_op);
                agregar_a_paquete(paquete, contenido, strlen(contenido) + 1);
                agregar_a_paquete(paquete, file, strlen(file) + 1);
                agregar_a_paquete(paquete, tag, strlen(tag) + 1);
                enviar_paquete(paquete, query_read->fd_query);
                eliminar_paquete(paquete);
                log_info(logger, "## Se envía un mensaje de lectura de la Query <%d> en el Worker <%d> al Query Control", query_read->id, worker_read->id);
                list_destroy_and_destroy_elements(lista, free);
            break;
            
        case WORKER_FS_ERROR:
            lista = recibir_paquete(*cliente_fd);
            if (!lista){
                log_error(logger, "WORKER_FS_ERROR: paquete NULL");
                break;
            }
            uint8_t query_id2 = *(uint8_t *)list_get(lista, 0);
            uint8_t error_code = *(uint8_t *)list_get(lista, 1);

            log_error(logger, "WORKER_FS_ERROR -> Query=%d ErrorCode=%d", query_id2, error_code);

            enviar_error_a_query_control(query_id2, error_code, logger);
            worker *w = buscar_worker_por_query_id(query_id2, logger);
            if (w){
                interrumpir_error(w);
                pthread_mutex_lock(&w->mutex);
                w->libre = true;
                w->query_id = 0;
                w->prioridad = UINT8_MAX;
                pthread_mutex_unlock(&w->mutex);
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

int esperar_cliente(int socket_servidor, t_log *logger){
    inicializar_listas();
    inicializar_semaforos();
    pthread_t thread_replanificador;
    pthread_create(&thread_replanificador, NULL, hilo_replanificador, (void *)logger);
    pthread_detach(thread_replanificador);
    while (1){
        int cliente_fd = accept(socket_servidor, NULL, NULL);
        //log_info(logger, "Se conectó un cliente!");

        argumentos_hilo *args = malloc(sizeof(argumentos_hilo));
        args->cliente_fd = cliente_fd;
        args->unLogger = logger;

        pthread_t thread;
        pthread_create(&thread, NULL, atender_cliente, (void *)args);
        pthread_detach(thread);
    }
}