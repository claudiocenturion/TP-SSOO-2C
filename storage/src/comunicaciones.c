#include "comunicaciones.h"
#include "envios_worker.h"
#include "instrucciones.h"
t_list* lista_workers;

extern uint32_t BLOCK_SIZE;
extern uint32_t FS_SIZE;
void inicializar_listas(void){
    lista_workers = list_create();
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
    enviar_tamanio_bloque(socket_cliente, BLOCK_SIZE);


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
    probando* inst = NULL;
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

        case WORKER:
            lista = recibir_paquete(*cliente_fd);
            uint16_t identificador = *(uint16_t*) list_get(lista, 0);
            worker* worker_nuevo = crear_worker(identificador,*cliente_fd);
            list_add(lista_workers, worker_nuevo);
            puts("DEBUG\n");
            log_info(logger,"Se conecta el Worker %d - Cantidad total de Workers: %d",worker_nuevo->id, list_size(lista_workers));
            break;
        
        case CREATE:
            inst =recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
            }
            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file_tag: %s", inst->file_tag);
            log_info(logger, " - file: %s", inst->file);
            log_info(logger, " - tag: %s", inst->tag);
            log_info(logger, " - direccion: %s", inst->direccion);
            log_info(logger, " - contenido: %s", inst->contenido);
            log_info(logger, " - tamanio: %u", inst->tamanio);
            log_info(logger, " - file_tag_destino: %s", inst->file_tag_destino);
            crear_file_tag(inst->file, inst->tag);
            free(inst);
        break;
        
        case TRUNCATE:
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instruccion del Worker");
            }
            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file: %s", inst->file);
            log_info(logger, " - tag: %s", inst->tag);
            log_info(logger, " - tamanio: %d", inst->tamanio);
            modificar_tamanio(inst->file, inst->tag, inst->tamanio);
        break;

        case WRITE:
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instruccion del Worker");
                break;
            }
        
            log_info(logger, "PAGE FAULT detectado en Worker");
            log_info(logger, " - file: %s", inst->file);
            log_info(logger, " - tag: %s", inst->tag);
            log_info(logger, " - direccion: %s", inst->direccion);
        
            //recibir paginas en un while hasta que llegue un -1 (65535 como uint16_t)
            uint16_t nro_pagina;
            while (1) {
                recv(*cliente_fd, &nro_pagina, sizeof(uint16_t), MSG_WAITALL);
                
                // 65535 (0xFFFF) es el valor que representa -1 cuando se lee como uint16_t
                // de un int -1 en little endian
                if (nro_pagina == 65535) {
                    log_info(logger, "Worker indico fin de solicitudes de paginas");
                    break;
                }
                
                log_info(logger, "Worker solicito la pagina %d", nro_pagina);
            
                //enviar bloque al worker
                enviar_bloque_a_worker(*cliente_fd, inst->file, inst->tag, nro_pagina, logger);
            }
        
            break;

        case READ:
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
            }
            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file_tag: %s", inst->file_tag);
            log_info(logger, " - file: %s", inst->file);
        break;
        
        case TAG:
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
            }
            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file_tag: %s", inst->file_tag);
            log_info(logger, " - file: %s", inst->file);
        break;
        case COMMIT:
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
            }
            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file_tag: %s", inst->file_tag);
            log_info(logger, " - file: %s", inst->file);
        break;
        case FLUSH:
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
            }
            log_info(logger, "Instrucción recibida:");
        case -1:
            desconectar_modulo(handshake, *cliente_fd, logger);
            free(cliente_fd);
            return NULL;

        case ESCRIBIR_BLOQUE:
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
            }
            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file: %s", inst->file);
            log_info(logger, " - tag: %s", inst->tag);
            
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