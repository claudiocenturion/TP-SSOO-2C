#include "comunicaciones.h"
#include "envios_worker.h"
#include "storage.h"
#include "errores.h"
#include "instrucciones.h"
t_list* lista_workers;

extern int RETARDO_OPERACION;
extern uint32_t BLOCK_SIZE;
extern uint32_t FS_SIZE;
void inicializar_listas(void){
    lista_workers = list_create();
}
#define COLOR_RESET   "\033[0m"
#define COLOR_ROJO    "\033[1;31m"
#define COLOR_VERDE   "\033[1;32m"
#define COLOR_AMARILLO "\033[1;33m"
#define COLOR_AZUL    "\033[1;34m"
#define COLOR_MAGENTA "\033[1;35m"
#define COLOR_CIAN    "\033[1;36m"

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
            list_destroy_and_destroy_elements(lista, free);
            break;
        
        case CREATE:{
            inst =recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
            }
            t_fs_error err = validar_filetag_no_existe(PUNTO_MONTAJE, inst->file, inst->tag);

            if (err) { storage_enviar_error(*cliente_fd, inst->query_id, err); free(inst); break; }

            //printf("QUERYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYYY: %d\n", inst->query_id);

            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file_tag: %s", inst->file_tag);
            log_info(logger, " - file: %s", inst->file);
            log_info(logger, " - tag: %s", inst->tag);
            log_info(logger, " - direccion: %s", inst->direccion);
            log_info(logger, " - contenido: %s", inst->contenido);
            log_info(logger, " - tamanio: %u", inst->tamanio);
            log_info(logger, " - file_tag_destino: %s", inst->file_tag_destino);

            usleep(RETARDO_OPERACION * 1000);

            crear_file_tag(inst->file, inst->tag, inst->query_id);

            storage_enviar_ok(*cliente_fd, inst->query_id);
            free(inst->instruccion);
            free(inst->file_tag);
            free(inst->file);
            free(inst->tag);
            free(inst->direccion);
            free(inst->contenido);
            free(inst->file_tag_destino);
            free(inst);
        break;
        }   
        case TRUNCATE:{
            inst = recibir_instruccion(*cliente_fd);

            if (inst == NULL) {
                log_error(logger, "Error al recibir instruccion del Worker");
            }

            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file: %s", inst->file);
            log_info(logger, " - tag: %s", inst->tag);
            log_info(logger, " - tamanio: %d", inst->tamanio);

            t_fs_error err = validar_truncate_multiplo(inst->tamanio, BLOCK_SIZE);
            if (err) { storage_enviar_error(*cliente_fd, inst->query_id, err); free(inst); break; }

            char meta_path[512];
            err = validar_filetag_existe(PUNTO_MONTAJE, inst->file, inst->tag, meta_path, sizeof(meta_path));
            if (err) { storage_enviar_error(*cliente_fd, inst->query_id, err); free(inst); break; }

            t_config* meta = config_create(meta_path);
            if (!meta) { storage_enviar_error(*cliente_fd, inst->query_id, FS_ERR_FILETAG_INEXISTENTE); free(inst); break; }

            err = validar_no_commited_para_escritura(meta);
            config_destroy(meta);

            if (err) { storage_enviar_error(*cliente_fd, inst->query_id, err); free(inst); break; }
            usleep(RETARDO_OPERACION * 1000);
            modificar_tamanio(inst->file, inst->tag, inst->tamanio, inst->query_id);
            storage_enviar_ok(*cliente_fd, inst->query_id);
            free(inst->instruccion);
            free(inst->file);
            free(inst->tag);
            free(inst->file_tag);
            free(inst->direccion);
            free(inst->contenido);
            free(inst->file_tag_destino);
            free(inst);
        break;
        }
        case WRITE:{
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instruccion del Worker");
                break;
            }
        
            log_info(logger, "PAGE FAULT detectado en Worker");
            log_info(logger, " - file: %s", inst->file);
            log_info(logger, " - tag: %s", inst->tag);
            log_info(logger, " - direccion: %s", inst->direccion);
        
            uint16_t nro_pagina;
            while (1) {
                recv(*cliente_fd, &nro_pagina, sizeof(uint16_t), MSG_WAITALL);
                if(nro_pagina != 65534 && nro_pagina != 65535){
                    enviar_bloque_a_worker(*cliente_fd, inst->file, inst->tag, nro_pagina, logger,inst->query_id);
                }
                if (nro_pagina == 65535) {
                    log_info(logger, "Worker indico fin de solicitudes de paginas");
                    break;
                }
               

                log_info(logger, "Worker solicito la pagina %d", nro_pagina);
            
                //enviar bloque al worker
                //enviar_bloque_a_worker(*cliente_fd, inst->file, inst->tag, nro_pagina, logger);
            }
            free(inst);
            break;
        }
        case READ:{
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
            }
            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file_tag: %s", inst->file_tag);
            log_info(logger, " - file: %s", inst->file);
            free(inst->instruccion);
            free(inst->file_tag);
            free(inst->file);
            free(inst->tag);
            free(inst->direccion);
            free(inst->contenido);
            free(inst->file_tag_destino);
            free(inst);
        break;
        }    
        case TAG:{
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker (TAG)");
                break;
            }

            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file_origen: %s", inst->file);
            log_info(logger, " - tag_origen: %s", inst->tag);
            log_info(logger, " - file_destino: %s", inst->file_tag_destino);
            char* file_destino = strtok(inst->file_tag_destino, ":");
            char* tag_destino = strtok(NULL, ":");

            char meta_path[512];
            t_fs_error err = validar_filetag_existe(PUNTO_MONTAJE, inst->file, inst->tag, meta_path, sizeof(meta_path));
            if (!err) err = validar_filetag_no_existe(PUNTO_MONTAJE, file_destino, tag_destino);

            if (err) {
                storage_enviar_error(*cliente_fd, inst->query_id, err);
            } else {
                usleep(RETARDO_OPERACION * 1000);
                tag_file(inst->file, inst->tag, file_destino, tag_destino, inst->query_id);
                storage_enviar_ok(*cliente_fd, inst->query_id);
            }
            free(inst->instruccion);
            free(inst->file_tag);
            free(inst->file);
            free(inst->tag);
            free(inst->direccion);
            free(inst->contenido);
            free(inst->file_tag_destino);
            free(inst);
        break;
    }
        case COMMIT:{
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
            }
            log_info(logger, "Instrucción recibida:");
            log_info(logger, " - instruccion: %s", inst->instruccion);
            log_info(logger, " - file_tag: %s", inst->file_tag);
            log_info(logger, " - file: %s", inst->file);

            char meta_path[512];
            t_fs_error err = validar_filetag_existe(PUNTO_MONTAJE, inst->file, inst->tag, meta_path, sizeof(meta_path));
            if (err) { storage_enviar_error(*cliente_fd, inst->query_id, err); free(inst); break; }

            usleep(RETARDO_OPERACION * 1000);
            commit_file_tag(inst->file, inst->tag, inst->query_id);

            storage_enviar_ok(*cliente_fd, inst->query_id);
            free(inst->instruccion);
            free(inst->file_tag);
            free(inst->file);
            free(inst->tag);
            free(inst->direccion);
            free(inst->contenido);
            free(inst->file_tag_destino);
            free(inst);
        }

        break;
        case FLUSH: {
            inst = recibir_instruccion(*cliente_fd);
            if (inst == NULL) {
                log_error(logger, "Error al recibir instrucción del Worker");
                break;
            }
            log_info(logger, "Instrucción recibida: FLUSH");
            log_info(logger, " - file: %s", inst->file);
            log_info(logger, " - tag: %s", inst->tag);

            // Recibir nro de página
            uint16_t nro_pagina;
            recv(*cliente_fd, &nro_pagina, sizeof(uint16_t), MSG_WAITALL);

            // Recibir contenido de la página
            char* buffer = malloc(BLOCK_SIZE);
            recv(*cliente_fd, buffer, BLOCK_SIZE, MSG_WAITALL);

            log_info(logger, "FLUSH: Worker envia pagina %d de %s:%s para persistir", nro_pagina, inst->file, inst->tag);

           // flush_bloque_logico(inst->file, inst->tag, nro_pagina, buffer, logger, 66);

            free(buffer);
            free(inst->instruccion);
            free(inst->file_tag);
            free(inst->file);
            free(inst->tag);
            free(inst->direccion);
            free(inst->contenido);
            free(inst->file_tag_destino);
            free(inst);
            break;
    }
        case -1:
            desconectar_modulo(handshake, *cliente_fd, logger);
            free(cliente_fd);
            return NULL;

        case PAGE_FAULT:{
            lista = recibir_paquete(*cliente_fd);
            int* file_len = list_get(lista, 0);
            char* file = malloc(*file_len);
            memcpy(file, list_get(lista, 1), *file_len);
            int* tag_len = list_get(lista, 2);
            char* tag = malloc(*tag_len);
            memcpy(tag, list_get(lista, 3), *tag_len);
            int nro_pag = *(int*)list_get(lista, 4);

            uint8_t query_id = *(uint8_t*)list_get(lista, 5);
            log_info(logger, "el archivo es %s y el tag es %s y el nro de pagina es %d", file, tag, nro_pag);
            //enviar_pagina_al_storage_desde_marco(*cliente_fd, file, tag, nro_marco);
            usleep(RETARDO_OPERACION * 1000);
            int resultado_read = enviar_bloque_a_worker(*cliente_fd, file, tag, nro_pag, logger, query_id);
            log_info(logger, "Resultado de la lectura: %d", resultado_read);
            if(resultado_read == -1){
                uint32_t place_holder = 655;
                storage_enviar_error(*cliente_fd, place_holder, FS_ERR_LECTURA_NO_PERMITIDA);
            } else if(resultado_read == 0){
                uint32_t place_holder = 655;
                storage_enviar_ok(*cliente_fd, place_holder);
            }
            free(tag);
            free(file);
            list_destroy_and_destroy_elements(lista, free);
            break;
        }
        case ESCRIBIR_BLOQUE: {

            lista = recibir_paquete(*cliente_fd);
            int* file_name_len_ptr = list_get(lista, 0);
            int file_name_len = *file_name_len_ptr;
            char* file_name_recv = malloc(file_name_len + 1);
            memcpy(file_name_recv, list_get(lista, 1), file_name_len);
            file_name_recv[file_name_len] = '\0';
               
            int* tag_len_ptr = list_get(lista, 2);
            int tag_len = *tag_len_ptr;
            
            char* tag_recv = malloc(tag_len + 1);
            memcpy(tag_recv, list_get(lista, 3), tag_len);
            tag_recv[tag_len] = '\0';
            
            int* bloque_nro_ptr = list_get(lista, 4);
            int bloque_nro = *bloque_nro_ptr;
            int* tam_bloque_ptr = list_get(lista, 5);
            int tam_bloque = *tam_bloque_ptr;
            
            void* contenido_recv = malloc(tam_bloque);
            uint8_t operacion = *(uint8_t*)list_get(lista, 7);
            uint8_t query_id = *(uint8_t*)list_get(lista, 8);
            log_info(logger, "OPERACION: %d", operacion);

            memcpy(contenido_recv, list_get(lista, 6), tam_bloque);
            //logueame el contenido_recv, asegurate de que sea un string
            char* contenido_str = malloc(tam_bloque + 1);
            memcpy(contenido_str, contenido_recv, tam_bloque);
            contenido_str[tam_bloque] = '\0';
            log_info(logger, COLOR_AMARILLO "Contenido recibido: %s" COLOR_RESET, contenido_str);
            log_info(logger,"[ESCRIBIR_BLOQUE] file=%s tag=%s bloque=%d tam=%d",file_name_recv, tag_recv, bloque_nro, tam_bloque);
            printf("\n");
            usleep(RETARDO_OPERACION * 1000);
            int resultado = flush_bloque_logico(file_name_recv, tag_recv, bloque_nro, contenido_recv, logger, operacion, query_id);
            log_info(logger, "Resultado de la escritura: %d", resultado);
            if(resultado == -1){
                uint32_t place_holder = 655;
                storage_enviar_error(*cliente_fd, place_holder, FS_ERR_ESCRITURA_NO_PERMITIDA);
                log_info(logger,"Se mando error de ESCRITURA ARCHIVO COMMITED AL WORKER");
            } else if(resultado == -3){
                uint32_t place_holder = 655;
                storage_enviar_error(*cliente_fd, place_holder, FS_ERR_ESPACIO_INSUFICIENTE);
            } else if(resultado == 0){
                uint32_t place_holder = 655;
                storage_enviar_ok(*cliente_fd, place_holder);
            }

            free(contenido_str);
            free(file_name_recv);
            free(tag_recv);
            free(contenido_recv);
            list_destroy_and_destroy_elements(lista, free);
            
            break;
            }

        case DELETE:{
                inst = recibir_instruccion(*cliente_fd);
                if (inst == NULL) {
                    log_error(logger, "Error al recibir instrucción del Worker (DELETE)");
                    break;
                }

                log_info(logger, "Instrucción recibida:");
                log_info(logger, " - instruccion: %s", inst->instruccion);
                log_info(logger, " - file: %s", inst->file);
                log_info(logger, " - tag: %s", inst->tag);
                char meta_path[512];
                t_fs_error err = validar_filetag_existe(PUNTO_MONTAJE, inst->file, inst->tag, meta_path, sizeof(meta_path));
                if (err) { storage_enviar_error(*cliente_fd, inst->query_id, err); free(inst); break; }

                usleep(RETARDO_OPERACION * 1000);
                delete_file_tag(inst->file, inst->tag, inst->query_id);
                storage_enviar_ok(*cliente_fd, inst->query_id); 

                free(inst->instruccion);
                free(inst->file_tag);
                free(inst->file);
                free(inst->tag);
                free(inst->direccion);
                free(inst->contenido);
                free(inst->file_tag_destino);
                free(inst);
            break;
        }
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