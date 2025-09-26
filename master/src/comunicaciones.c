#include "comunicaciones.h"
#include "planificador.h"
t_list* lista_workers;
t_list* lista_querys;
t_queue *cola_ready;

void inicializar_listas(void){
    lista_workers = list_create();
    lista_querys = list_create();
    cola_ready = queue_create();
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
                PCB* eliminado = list_remove(lista_querys, i);
                log_info(logger,"Se desconecta un Query Control. Se finaliza la Query %d con prioridad %d. Nivel multiprocesamiento %d",query_aux->id,query_aux->prioridad,list_size(lista_querys));
                free(eliminado);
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
            
            log_info(logger, "Registrado QUERY (fd=%d): path=%s prioridad=%d", *cliente_fd, path, prioridad);
            PCB *query = crear_pcb(*cliente_fd, path, path_len, prioridad);
            list_add(lista_querys, query); //agregamos el path de la query a la cola 
            // Reenviar al worker si hay alguno disponible
            //if (list_size(lista_workers) > 0) { /* En vez de este if va a tener que ser una funcion 
            //de planificador de worker que nos devuelva el worker disponible segun prioridad y si esta disponible.
            //*/
                // fuera del if asignarle el path al worker devuelto anteriormente
                // cambiarle el estado a EXEC a la pcb
               // poner el worker en ocupado
            queue_push(cola_ready,query);    
            log_warning(logger,"Entra a la cola de READY");
            worker *worker_prueba = seleccionar_worker(lista_workers, prioridad);
          
            
                
            if(worker_prueba!=NULL){
                queue_pop(cola_ready);
                log_warning(logger,"SALE de la cola de READY");
                worker_prueba->libre = false;
                query->estado=EXEC;
                log_info(logger,"El Worker seleccionado es el WORKER :%d con fd:%d",worker_prueba->id,worker_prueba->cpu_fd);
                send(worker_prueba->cpu_fd, &path_len, sizeof(uint32_t), 0);
                send(worker_prueba->cpu_fd, path, path_len, 0);
                send(worker_prueba->cpu_fd, &(query->id), sizeof(uint8_t), 0);
                log_warning(logger,"Se envio el ID de la QUERY al worker");
                            
                worker *unWorker = (worker*)list_get(lista_workers, 0);/*NO SE LIBERA!!!!!
                            NO HACER FREE A LOS PUNTEROS OBTENIDOS CON list_get() salvo q no los usemos mas
                            porque en el case -1 le hace free() al desonectarse. Este puntero hace referencia al 
                            worker que esta en la lista por lo tanto no hay q liberarlo fuera de ella.*/
                            //send(unWorker->cpu_fd, &path_len, sizeof(uint32_t), 0); ANTERIOR
                            //send(unWorker->cpu_fd, path, path_len, 0); ANTERIOR
                printf("EL PATH SE MANDO\n");
                            //log_info(logger, "Se envía la Query <%d> al Worker <%d>", query->id, unWorker->id);ANTERIOR
                log_info(logger, "Se envía la Query <%d> al Worker <%d>", query->id, worker_prueba->id);
                }else log_error(logger, "No hay WORKER DISPONIBLE, no se puede reenviar el path"); 
                
                //free(unWorker);ANTERIOR
                //free(worker_prueba);
           // } else {
              //  
            //}
            list_destroy_and_destroy_elements(lista, free);
            free(path);
            break;

        case WORKER:
            lista = recibir_paquete(*cliente_fd);
            uint16_t identificador = *(uint16_t*) list_get(lista, 0);
            worker* worker_nuevo = crear_worker(identificador,*cliente_fd);
            list_add(lista_workers, worker_nuevo);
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
                if (!queue_is_empty(cola_ready)) {
                    PCB* query_next = (PCB*) queue_pop(cola_ready);
                    log_info(logger, "Asignando Query %d desde READY al Worker %d",
                            query_next->id, worker_terminado->id);    

                    query_next->estado = EXEC;
                    worker_terminado->libre = false;

                    uint32_t path_len = query_next->path_length;
                    printf("EL PATH LENGTH ES: %d\n", path_len);
                    printf("EL PATH ES: %s\n", query_next->path_query);
                    send(worker_terminado->cpu_fd, &path_len, sizeof(uint32_t), 0);
                    send(worker_terminado->cpu_fd, query_next->path_query, path_len, 0);
                    send(worker_terminado->cpu_fd, &(query_next->id), sizeof(uint8_t), 0);

                    log_info(logger, "Se envia la Query <%d> al Worker <%d>",
                            query_next->id, worker_terminado->id);
                } else {
                    log_info(logger, "No hay queries en READY para asignar al Worker %d",
                            worker_terminado->id);
                }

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