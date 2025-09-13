#include "servidor.h"
#include <commons/error.h>
//utils del tp0
typedef struct {
    int cliente_fd;
    t_log* unLogger;
} argumentos_hilo;

int sockets_modulos[10] = { -1 };

int iniciar_servidor(int puerto, t_log* logger) {
    int err;
    int socket_servidor;
    struct addrinfo hints, *servinfo;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    char puerto_str[6];
    snprintf(puerto_str, sizeof(puerto_str), "%d", puerto);
    err = getaddrinfo(NULL, puerto_str, &hints, &servinfo);

    if (err != 0) {
        log_error(logger, "No se pudo crear el socket del servidor");
        abort();
    }

    socket_servidor = socket(servinfo->ai_family, servinfo->ai_socktype, servinfo->ai_protocol);
    err = setsockopt(socket_servidor, SOL_SOCKET, SO_REUSEPORT, &(int){1}, sizeof(int));
    if (err == -1) {
        log_error(logger, "No se pudo liberar un puerto");
        abort();
    }

    err = bind(socket_servidor, servinfo->ai_addr, servinfo->ai_addrlen);
    if (err == -1) {
        log_error(logger, "No se pudo hacer bind");
        abort();
    }

    err = listen(socket_servidor, SOMAXCONN);
    if (err == -1) {
        log_error(logger, "No se pudieron escuchar las conexiones entrantes");
        abort();
    }

    freeaddrinfo(servinfo);
    log_trace(logger, "Listo para escuchar a mi cliente en puerto %d", puerto);
    return socket_servidor;
}


int recibir_operacion(int socket_cliente) {
    int cod_op;
    if (recv(socket_cliente, &cod_op, sizeof(int), MSG_WAITALL) > 0)
        return cod_op;
    else {
        close(socket_cliente);
        return -1;
    }
}

void* recibir_buffer(int* size, int socket_cliente) {
    void* buffer;
    recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
    buffer = malloc(*size);
    recv(socket_cliente, buffer, *size, MSG_WAITALL);
    return buffer;
}

void recibir_mensaje(int socket_cliente, t_log* logger) {
    int size;
    char* buffer = recibir_buffer(&size, socket_cliente);
    log_info(logger, "Me llegó el mensaje %s", buffer);
    free(buffer);
}

void recibir_path(int socket_query, int socket_worker ,t_log* logger) {
    int size;
    char* buffer = recibir_buffer(&size, socket_query);
    send(socket_worker,buffer, size ,0);
    log_info(logger, "Me llegó el mensaje %s", buffer);
    free(buffer);
}


char* recibir_mensaje_con_respuesta(int socket_cliente, t_log* logger) {
    int size;
    char* buffer = recibir_buffer(&size, socket_cliente);
    if (buffer == NULL) {
        return NULL;
    }
    
    char* mensaje = malloc(size);
    memcpy(mensaje, buffer, size);
    free(buffer);
    
    return mensaje;
}

t_list* recibir_paquete(int socket_cliente) {
    int size;
	int desplazamiento = 0;
	void * buffer;
	t_list* valores = list_create();
	int tamanio;

	buffer = recibir_buffer(&size, socket_cliente);
	while(desplazamiento < size)
	{
		memcpy(&tamanio, buffer + desplazamiento, sizeof(int));
		desplazamiento+=sizeof(int);
		char* valor = malloc(tamanio);
		memcpy(valor, buffer+desplazamiento, tamanio);
		desplazamiento+=tamanio;
		list_add(valores, valor);
        
    }
    
    free(buffer);
    return valores;
}

void iterator(char* value) {
	// Usar printf temporalmente para evitar el problema con logger global
	printf("Valor recibido: %s\n", value);
}


/*void* atender_cliente(void* args_ptr) {
    argumentos_hilo* args = (argumentos_hilo*) args_ptr;
    int cliente_fd = args->cliente_fd;
    t_log* logger = args->unLogger;
    free(args); 
    int sockets_modulos[10];
    // --- HANDSHAKE ---
    int32_t handshake;
    int32_t resultOk = 0, resultError = -1;
    size_t bytes = recv(cliente_fd, &handshake, sizeof(int32_t), MSG_WAITALL);

    if (bytes != sizeof(int32_t) || (handshake < 2 || handshake > 5)) {
        log_error(logger, "Handshake inválido");
        send(cliente_fd, &resultError, sizeof(int32_t), 0);
        close(cliente_fd);
        return NULL;
    }

    sockets_modulos[handshake] = cliente_fd;  // guardo el fd
    send(cliente_fd, &resultOk, sizeof(int32_t), 0);

    log_info(logger, "Se conectó el módulo %d en socket %d", handshake, cliente_fd);

    // --- LOOP ---
    while (1) {
        int cod_op = recibir_operacion(cliente_fd);

        switch (cod_op) {
        case MENSAJE: {
            char* msg = recibir_mensaje(cliente_fd, logger);
            log_info(logger, "Reenvío mensaje del módulo %d", handshake);

            // ejemplo: reenvío todo lo que venga de QUERY hacia WORKER
            if (handshake == 2 && sockets_modulos[3] > 0) {
                send(sockets_modulos[3], msg, strlen(msg)+1, 0);
            }
            free(msg);
            break;
        }
        case PAQUETE: {
            t_list* lista = recibir_paquete(cliente_fd);
            // reenviar paquete a otro módulo si corresponde
            if (handshake == 3 && sockets_modulos[2] > 0) {
                enviar_paquete(lista, sockets_modulos[2]);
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
}
*/




/*void* atender_cliente(void* args_ptr) {
    argumentos_hilo* args = (argumentos_hilo*) args_ptr;
    int cliente_fd = args->cliente_fd;
   // int * worker_fd = args-> worker_fd;
    t_log* logger = args->unLogger;

    free(args); 

    // --- HANDSHAKE ---
    size_t bytes;
    int32_t handshake;
    int32_t resultOk = 0;
    int32_t resultError = -1;

    bytes = recv(cliente_fd, &handshake, sizeof(int32_t), MSG_WAITALL);
    if (bytes != sizeof(int32_t) || handshake != 2) {
        log_error(logger, "Handshake fallido con el cliente");
        bytes = send(cliente_fd, &resultError, sizeof(int32_t), 0);
        close(cliente_fd);
        return NULL;
    }
    bytes = send(cliente_fd, &resultOk, sizeof(int32_t), 0);
    log_info(logger, "Handshake exitoso con el cliente");

    t_list* lista;
    while (1) {
        int cod_op = recibir_operacion(cliente_fd);
        switch (cod_op) {
        case MENSAJE:
            recibir_mensaje(cliente_fd, logger);
            break;
        case PAQUETE:
            lista = recibir_paquete(cliente_fd);
            log_info(logger, "Me llegaron los siguientes valores:\n");
            list_iterate(lista, (void*) iterator);
            list_destroy_and_destroy_elements(lista, free);
            break;
        case QUERY:
            log_info(logger, "Recibí QUERY");
            break;
        case QUERY_PATH:
            recibir_path(cliente_fd, socket_worker, logger);
            break;
        case -1:
            log_error(logger, "El cliente se desconectó. Terminando servidor");
            close(cliente_fd);
            return NULL;
        default:
            log_warning(logger,"Operación desconocida. No quieras meter la pata");
            break;
        }
    }
    return NULL;
}*/

/*void* atender_cliente(void* args_ptr) {
    argumentos_hilo* args = (argumentos_hilo*) args_ptr;
    int cliente_fd = args->cliente_fd;
    t_log* logger = args->unLogger;
    size_t bytes;
    int32_t handshake;
    int32_t resultOk = 0;
    int32_t resultError = -1;
    t_list* modulos = list_create();
    free(args); 

    t_list* lista;
    while (1) {
        int cod_op = recibir_operacion(cliente_fd);
        switch (cod_op) {
        case MENSAJE:
            recibir_mensaje(cliente_fd, logger);
            break;
        case PAQUETE:
            lista = recibir_paquete(cliente_fd);
            log_info(logger, "Me llegaron los siguientes valores:\n");
            list_iterate(lista, (void*) iterator);
            list_destroy_and_destroy_elements(lista, free);
            break;

        case QUERY:
            
            bytes = recv(cliente_fd, &handshake, sizeof(int32_t), MSG_WAITALL);
                if (bytes != sizeof(int32_t) || handshake != 2) {
                log_error(logger, "Handshake fallido con el cliente");
                bytes = send(cliente_fd, &resultError, sizeof(int32_t), 0);
                //close(cliente_fd);
                return NULL;
            }
            bytes = send(cliente_fd, &resultOk, sizeof(int32_t), 0);
            log_info(logger, "Handshake exitoso con QUERY");
            printf("socket: %d\n", cliente_fd);
            int *socket_query=malloc(sizeof(int));
            *socket_query=cliente_fd;
            list_add(modulos, socket_query);
            list_get(modulos,0);
            break;

        case QUERY_PATH:
            recibir_mensaje(cliente_fd, logger);
            printf("socket: %d         ", cliente_fd);
            break;
        case WORKER:
            
            bytes = recv(cliente_fd, &handshake, sizeof(int32_t), MSG_WAITALL);
                if (bytes != sizeof(int32_t) || handshake != 3) {
                log_error(logger, "Handshake fallido con el cliente");
                bytes = send(cliente_fd, &resultError, sizeof(int32_t), 0);
                close(cliente_fd);
                return NULL;
            }
            bytes = send(cliente_fd, &resultOk, sizeof(int32_t), 0);
            log_info(logger, "Handshake exitoso con WORKER");
            printf("socket: %d         ", cliente_fd);
            break;
        case -1:
            log_error(logger, "El cliente se desconectó. Terminando servidor");
            close(cliente_fd);
            return NULL;
        default:
            log_warning(logger,"Operación desconocida. No quieras meter la pata");
            break;
        }
    }
    return NULL;
}*/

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

    // --- HANDSHAKE inicial ---
    bytes = recv(cliente_fd, &handshake, sizeof(int32_t), MSG_WAITALL);
    if (bytes != sizeof(int32_t) || handshake < QUERY || handshake > MASTER) {
        log_error(logger, "Handshake inválido");
        send(cliente_fd, &resultError, sizeof(int32_t), 0);
        close(cliente_fd);
        return NULL;
    }

    // Registrar el módulo
    sockets_modulos[handshake] = cliente_fd;
    send(cliente_fd, &resultOk, sizeof(int32_t), 0);
    log_info(logger, "Handshake exitoso con módulo %d (fd=%d)", handshake, cliente_fd);

    // --- LOOP principal ---
    while (1) {
        int cod_op = recibir_operacion(cliente_fd);

        switch (cod_op) {
        case MENSAJE: {
            recibir_mensaje(cliente_fd, logger);
            break;
        }
        case PAQUETE: {
            t_list* lista = recibir_paquete(cliente_fd);
            log_info(logger, "Me llegó un paquete del módulo %d", handshake);
            list_iterate(lista, (void*) iterator);
            list_destroy_and_destroy_elements(lista, free);
            break;
        }
        case QUERY_PATH: {
            int size;
            char* path = recibir_buffer(&size, cliente_fd);
            log_info(logger, "Path recibido de QUERY: %s", path);

            if (sockets_modulos[WORKER] > 0) {
                // Enviar al WORKER
                send(sockets_modulos[WORKER], &size, sizeof(int), 0);
                send(sockets_modulos[WORKER], path, size, 0);
                log_info(logger, "Path reenviado al WORKER (fd=%d)", sockets_modulos[WORKER]);
            } else {
                log_error(logger, "No hay WORKER conectado, no se puede reenviar el path");
            }
            free(path);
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
