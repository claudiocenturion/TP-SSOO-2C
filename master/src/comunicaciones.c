#include "comunicaciones.h"

int sockets_modulos[10] = { -1 };

void registrar_modulo(int cliente_fd, int handshake, t_log* logger) {
    sockets_modulos[handshake] = cliente_fd;
    int32_t resultOk = 0;
    send(cliente_fd, &resultOk, sizeof(int32_t), 0);
    log_info(logger, "Handshake exitoso con módulo %d (fd=%d)", handshake, cliente_fd);
}

void* atender_cliente(void* args_ptr) {
    argumentos_hilo* args = (argumentos_hilo*) args_ptr;
    int cliente_fd = args->cliente_fd;
    t_log* logger   = args->unLogger;
    free(args);

    int32_t handshake;
    int32_t resultOk = 0, resultError = -1;
    size_t bytes;


    bytes = recv(cliente_fd, &handshake, sizeof(int32_t), MSG_WAITALL);
    if (bytes != sizeof(int32_t) || handshake < QUERY || handshake > MASTER) {
        log_error(logger, "Handshake inválido");
        send(cliente_fd, &resultError, sizeof(int32_t), 0);
        close(cliente_fd);
        return NULL;
    }

    sockets_modulos[handshake] = cliente_fd;
    send(cliente_fd, &resultOk, sizeof(int32_t), 0);
    log_info(logger, "Handshake exitoso con módulo %d (fd=%d)", handshake, cliente_fd);

    t_list* lista;
    while (1) {
        int cod_op = recibir_operacion(cliente_fd);

        switch (cod_op) {
        case MENSAJE: {
            recibir_mensaje(cliente_fd, logger);
            break;
        }
        case PAQUETE: {
            lista = recibir_paquete(cliente_fd);
			log_info(logger, "Me llegaron los siguientes valores:\n");
			list_iterate(lista, (void*) iterator);
            break;
        }
        case QUERY_PATH: {
            t_list* lista = recibir_paquete(cliente_fd);
            uint32_t path_len = *(uint32_t*) list_get(lista, 0);
            char* path = list_get(lista, 1);
            uint8_t prioridad = *(uint8_t*) list_get(lista, 2);

            log_info(logger, "Servidor recibió QUERY_PATH: path=%s prioridad=%d", path, prioridad);

                if (sockets_modulos[WORKER] > 0) {
                    send(sockets_modulos[WORKER], &path_len, sizeof(uint32_t), 0);
                    send(sockets_modulos[WORKER], path, path_len, 0);
                    log_info(logger, "Servidor reenvió el path al WORKER (fd=%d)", sockets_modulos[WORKER]);
                } else {
                    log_error(logger, "No hay WORKER conectado, no se puede reenviar el path");
                }

                list_destroy_and_destroy_elements(lista, free);
                break;
        }
        case -1:
            log_error(logger, "Módulo %d desconectado", handshake);
            sockets_modulos[handshake] = -1;
            close(cliente_fd);
            return NULL;
        default:
            log_warning(logger, "Operación desconocida de módulo %d", handshake);
            break;
        }
    }

    return NULL;
}

int esperar_cliente(int socket_servidor, t_log* logger) {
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