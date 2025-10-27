#include "servidor.h"
#include <commons/error.h>
//utils del tp0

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

void* recibir_buffer(uint32_t* size, int socket_cliente) {
    void* buffer;
    recv(socket_cliente, size, sizeof(uint32_t), MSG_WAITALL);
    buffer = malloc(*size);
    recv(socket_cliente, buffer, *size, MSG_WAITALL);
    return buffer;
}
/*void* recibir_buffer(int* size, int socket_cliente) {
    void* buffer;
    recv(socket_cliente, size, sizeof(int), MSG_WAITALL);
    buffer = malloc(*size);
    recv(socket_cliente, buffer, *size, MSG_WAITALL);
    return buffer;
}*/

/*void recibir_mensaje(int socket_cliente, t_log* logger) {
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
}*/
void recibir_mensaje(int socket_cliente, t_log* logger) {
    uint32_t size;
    char* buffer = recibir_buffer(&size, socket_cliente);
    log_info(logger, "Me llegó el mensajeoooo %s", buffer);
    free(buffer);
}

void recibir_path(int socket_query, int socket_worker ,t_log* logger) {
    uint32_t size;
    char* buffer = recibir_buffer(&size, socket_query);
    send(socket_worker,buffer, size ,0);
    log_info(logger, "Me llegó el mensaje %s", buffer);
    free(buffer);
}

/*void recibir_mensaje_worker(int socket_cliente, t_log* logger)
{
    int codigo_operacion;
    if (recv(socket_cliente, &codigo_operacion, sizeof(int), MSG_WAITALL) <= 0)
        return;

    int size;
    if (recv(socket_cliente, &size, sizeof(int), MSG_WAITALL) <= 0)
        return;

    char* buffer = malloc(size);
    if (recv(socket_cliente, buffer, size, MSG_WAITALL) <= 0) {
        free(buffer);
        return;
    }

    log_info(logger, "Me llego del worker: %s ", buffer);
    free(buffer);
}*/


char* recibir_mensaje_con_respuesta(int socket_cliente, t_log* logger) {
    uint32_t size;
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
    uint32_t size;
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
/*t_list* recibir_paquete(int socket_cliente) {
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
}*/

void iterator(char* value) {
	printf("Valor recibido: %s\n", value);
}

void iterator_int(int value) {
	printf("Valor recibido: %d\n", value);
}



